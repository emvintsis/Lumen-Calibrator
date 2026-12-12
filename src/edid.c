#define _POSIX_C_SOURCE 200809L
#include "edid.h"

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define EDID_BLOCK          128
#define CTA_EXTENSION_TAG   0x02
#define CTA_TAG_EXTENDED    7
#define CTA_EXT_COLORIMETRY 0x05
#define CTA_EXT_HDR_STATIC  0x06

#define EOTF_HLG_BIT  0x08
#define EOTF_PQ_BIT   0x04
#define BT2020_BITS   0xE0  /* BT2020cYCC, BT2020YCC, BT2020RGB */

static const unsigned char EDID_HEADER[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };

/* CTA-861-G 7.5.13: max and max frame-average use 50 * 2^(CV/32). */
static float luminance_from_cv(unsigned char cv)
{
    return 50.0f * powf(2.0f, (float)cv / 32.0f);
}

static void parse_hdr_static(const unsigned char *p, size_t len, EdidHdrInfo *info)
{
    /* p[0] is the extended tag, p[1] the EOTFs, p[2] the metadata types */
    if (len < 3)
        return;
    info->hdr_block = true;
    info->pq = (p[1] & EOTF_PQ_BIT) != 0;
    info->hlg = (p[1] & EOTF_HLG_BIT) != 0;
    if (len > 3 && p[3])
        info->max_nits = luminance_from_cv(p[3]);
    if (len > 4 && p[4])
        info->max_avg_nits = luminance_from_cv(p[4]);
    if (len > 5 && info->max_nits > 0.0f) {
        const float ratio = (float)p[5] / 255.0f;
        info->min_nits = info->max_nits * ratio * ratio / 100.0f;
    }
}

static void parse_cta_block(const unsigned char *b, EdidHdrInfo *info)
{
    const size_t dtd_offset = b[2];
    size_t i = 4;

    if (dtd_offset < 4 || dtd_offset > EDID_BLOCK - 1)
        return;
    while (i < dtd_offset) {
        const unsigned tag = b[i] >> 5;
        const size_t len = b[i] & 0x1F;
        const unsigned char *payload = b + i + 1;

        if (i + 1 + len > dtd_offset)
            break;
        if (tag == CTA_TAG_EXTENDED && len >= 1) {
            if (payload[0] == CTA_EXT_HDR_STATIC)
                parse_hdr_static(payload, len, info);
            else if (payload[0] == CTA_EXT_COLORIMETRY && len >= 2)
                info->bt2020 = info->bt2020 || (payload[1] & BT2020_BITS) != 0;
        }
        i += 1 + len;
    }
}

EdidHdrInfo edid_parse_hdr(const unsigned char *data, size_t len)
{
    EdidHdrInfo info = { 0 };

    if (!data || len < EDID_BLOCK || memcmp(data, EDID_HEADER, sizeof EDID_HEADER) != 0)
        return info;
    info.valid = true;

    const size_t blocks = len / EDID_BLOCK;
    const size_t extensions = data[126];
    for (size_t n = 1; n <= extensions && n < blocks; n++) {
        const unsigned char *b = data + n * EDID_BLOCK;
        if (b[0] == CTA_EXTENSION_TAG)
            parse_cta_block(b, &info);
    }
    return info;
}

#define DESCRIPTOR_START   54
#define DESCRIPTOR_SIZE    18
#define DESCRIPTOR_COUNT   4
#define DESCRIPTOR_TEXT    13
#define TAG_SERIAL_TEXT    0xFF

bool edid_parse_serial(const unsigned char *data, size_t len, char *out, size_t out_len)
{
    if (out_len == 0)
        return false;
    out[0] = '\0';
    if (!data || len < EDID_BLOCK || memcmp(data, EDID_HEADER, sizeof EDID_HEADER) != 0)
        return false;

    for (int i = 0; i < DESCRIPTOR_COUNT; i++) {
        const unsigned char *d = data + DESCRIPTOR_START + i * DESCRIPTOR_SIZE;
        if (d[0] != 0 || d[1] != 0 || d[3] != TAG_SERIAL_TEXT)
            continue;
        size_t n = 0;
        /* Text ends at a line feed, then is padded with spaces */
        while (n < DESCRIPTOR_TEXT && d[5 + n] != 0x0A && n + 1 < out_len)
            n++;
        while (n > 0 && d[5 + n - 1] == ' ')
            n--;
        memcpy(out, d + 5, n);
        out[n] = '\0';
        return n > 0;
    }
    return false;
}

void edid_strip_serial(const char *desc, const char *serial, char *out, size_t out_len)
{
    const size_t dl = strlen(desc), sl = serial ? strlen(serial) : 0;
    size_t keep = dl;

    if (sl > 0 && dl > sl + 1 && desc[dl - sl - 1] == ' ' && strcmp(desc + dl - sl, serial) == 0)
        keep = dl - sl - 1;
    if (out_len == 0)
        return;
    if (keep >= out_len)
        keep = out_len - 1;
    memcpy(out, desc, keep);
    out[keep] = '\0';
}

HdrSupport edid_classify(bool compositor_hdr, const EdidHdrInfo *info)
{
    if (compositor_hdr)
        return HDR_ACTIVE;
    if (!info || !info->valid)
        return HDR_UNKNOWN;
    return info->pq ? HDR_AVAILABLE : HDR_UNSUPPORTED;
}

static bool safe_connector(const char *c)
{
    if (!c || !c[0])
        return false;
    for (; *c; c++) {
        if (!((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '-'))
            return false;
    }
    return true;
}

/* Matches "card<N>-<connector>" exactly. */
static bool entry_matches(const char *entry, const char *connector)
{
    const char *dash = strchr(entry, '-');

    return strncmp(entry, "card", 4) == 0 && dash && strcmp(dash + 1, connector) == 0;
}

size_t edid_read_connector(const char *connector, unsigned char *buf, size_t cap)
{
    char path[512];
    size_t got = 0;

    if (!safe_connector(connector))
        return 0;
    DIR *dir = opendir("/sys/class/drm");
    if (!dir)
        return 0;
    for (struct dirent *e; (e = readdir(dir)) != NULL && got == 0;) {
        if (!entry_matches(e->d_name, connector))
            continue;
        snprintf(path, sizeof path, "/sys/class/drm/%s/edid", e->d_name);
        FILE *f = fopen(path, "rb");
        if (f) {
            got = fread(buf, 1, cap, f);
            fclose(f);
        }
    }
    closedir(dir);
    return got;
}
