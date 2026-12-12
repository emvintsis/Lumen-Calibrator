#include "../src/edid.h"
#include "check.h"

#include <math.h>
#include <string.h>

/* Synthetic two-block EDID: base block + CTA-861 extension with the given
 * data blocks. Only the fields the parser reads are filled in. */
static size_t make_edid(unsigned char *buf, const unsigned char *blocks, size_t blocks_len)
{
    static const unsigned char header[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };

    memset(buf, 0, 256);
    memcpy(buf, header, sizeof header);
    buf[126] = 1;                      /* one extension block */
    buf[128] = 0x02;                   /* CTA-861 tag         */
    buf[129] = 0x03;                   /* revision 3          */
    buf[130] = (unsigned char)(4 + blocks_len);
    memcpy(buf + 132, blocks, blocks_len);
    return 256;
}

static const unsigned char HDR10_DISPLAY[] = {
    0xE6, 0x06, 0x07, 0x01, 145, 120, 40,  /* HDR static: SDR+HDR+PQ, CVs */
    0xE3, 0x05, 0xC0, 0x00,                /* colorimetry: BT2020 YCC+RGB */
};

static void test_parses_hdr10_display(void)
{
    unsigned char edid[256];
    const size_t len = make_edid(edid, HDR10_DISPLAY, sizeof HDR10_DISPLAY);
    const EdidHdrInfo info = edid_parse_hdr(edid, len);

    CHECK(info.valid);
    CHECK(info.hdr_block);
    CHECK(info.pq);
    CHECK(!info.hlg);
    CHECK(info.bt2020);
    /* 50 * 2^(145/32) = 1156.1, as edid-decode reports for an AOC Q27G3XMN */
    CHECK(fabsf(info.max_nits - 1156.1f) < 0.5f);
    CHECK(fabsf(info.max_avg_nits - 50.0f * powf(2.0f, 120.0f / 32.0f)) < 0.5f);
    CHECK(fabsf(info.min_nits - info.max_nits * powf(40.0f / 255.0f, 2.0f) / 100.0f) < 1e-3f);
    CHECK(edid_classify(false, &info) == HDR_AVAILABLE);
    CHECK(edid_classify(true, &info) == HDR_ACTIVE);
}

static void test_hlg_only_is_not_hdr10(void)
{
    const unsigned char blocks[] = { 0xE3, 0x06, 0x09, 0x01 };  /* SDR + HLG */
    unsigned char edid[256];
    const EdidHdrInfo info = edid_parse_hdr(edid, make_edid(edid, blocks, sizeof blocks));

    CHECK(info.hlg);
    CHECK(!info.pq);
    CHECK(info.max_nits == 0.0f);
    CHECK(edid_classify(false, &info) == HDR_UNSUPPORTED);
}

static void test_sdr_display_without_extension(void)
{
    unsigned char edid[256];
    make_edid(edid, NULL, 0);
    edid[126] = 0;
    const EdidHdrInfo info = edid_parse_hdr(edid, 128);

    CHECK(info.valid);
    CHECK(!info.hdr_block);
    CHECK(edid_classify(false, &info) == HDR_UNSUPPORTED);
}

static void test_rejects_garbage(void)
{
    unsigned char junk[256] = { 0x12, 0x34 };

    CHECK(!edid_parse_hdr(junk, sizeof junk).valid);
    CHECK(!edid_parse_hdr(NULL, 0).valid);
    CHECK(!edid_parse_hdr(junk, 64).valid);
    CHECK(edid_classify(false, NULL) == HDR_UNKNOWN);
}

static void test_truncated_data_block_is_ignored(void)
{
    /* Declares 6 payload bytes but the DTD offset cuts it short */
    const unsigned char blocks[] = { 0xE6, 0x06, 0x0D };
    unsigned char edid[256];
    const EdidHdrInfo info = edid_parse_hdr(edid, make_edid(edid, blocks, sizeof blocks));

    CHECK(info.valid);
    CHECK(!info.hdr_block);
}

static void test_extension_count_beyond_data_is_safe(void)
{
    unsigned char edid[256];
    make_edid(edid, HDR10_DISPLAY, sizeof HDR10_DISPLAY);
    edid[126] = 7;  /* claims 7 extensions, only 1 present */

    CHECK(edid_parse_hdr(edid, 256).pq);
}

static void test_read_connector_rejects_path_tricks(void)
{
    unsigned char buf[16];

    CHECK(edid_read_connector("../../etc/passwd", buf, sizeof buf) == 0);
    CHECK(edid_read_connector("", buf, sizeof buf) == 0);
    CHECK(edid_read_connector(NULL, buf, sizeof buf) == 0);
    CHECK(edid_read_connector("NO-SUCH-CONNECTOR-9", buf, sizeof buf) == 0);
}

static void put_descriptor(unsigned char *edid, int slot, unsigned char tag, const char *text)
{
    unsigned char *d = edid + 54 + slot * 18;
    size_t n = strlen(text);

    memset(d, 0, 18);
    d[3] = tag;
    memset(d + 5, ' ', 13);
    memcpy(d + 5, text, n);
    if (n < 13)
        d[5 + n] = 0x0A;
}

static void test_parses_serial_descriptor(void)
{
    unsigned char edid[256];
    char serial[16];

    make_edid(edid, NULL, 0);
    put_descriptor(edid, 1, 0xFC, "Q27G3XMN");
    put_descriptor(edid, 2, 0xFF, "XLYS5JA000022");
    CHECK(edid_parse_serial(edid, 256, serial, sizeof serial));
    CHECK(strcmp(serial, "XLYS5JA000022") == 0);

    put_descriptor(edid, 2, 0xFF, "1234");
    CHECK(edid_parse_serial(edid, 256, serial, sizeof serial));
    CHECK(strcmp(serial, "1234") == 0);
}

static void test_serial_absent_or_invalid(void)
{
    unsigned char edid[256];
    char serial[16];

    make_edid(edid, NULL, 0);
    CHECK(!edid_parse_serial(edid, 256, serial, sizeof serial));
    CHECK(serial[0] == '\0');
    CHECK(!edid_parse_serial(NULL, 0, serial, sizeof serial));
    CHECK(!edid_parse_serial(edid, 256, serial, 0));
}

static void test_strip_serial(void)
{
    char out[64];

    edid_strip_serial("AOC Q27G3XMN XLYS5JA000022", "XLYS5JA000022", out, sizeof out);
    CHECK(strcmp(out, "AOC Q27G3XMN") == 0);
    /* Not a trailing word: unchanged */
    edid_strip_serial("AOC Q27G3XMNXLYS5JA000022", "XLYS5JA000022", out, sizeof out);
    CHECK(strcmp(out, "AOC Q27G3XMNXLYS5JA000022") == 0);
    edid_strip_serial("XLYS5JA000022", "XLYS5JA000022", out, sizeof out);
    CHECK(strcmp(out, "XLYS5JA000022") == 0);
    edid_strip_serial("AOC Q27G3XMN", NULL, out, sizeof out);
    CHECK(strcmp(out, "AOC Q27G3XMN") == 0);
    edid_strip_serial("AOC Q27G3XMN", "", out, 4);
    CHECK(strcmp(out, "AOC") == 0);
}

void run_edid_tests(void)
{
    test_parses_serial_descriptor();
    test_serial_absent_or_invalid();
    test_strip_serial();
    test_parses_hdr10_display();
    test_hlg_only_is_not_hdr10();
    test_sdr_display_without_extension();
    test_rejects_garbage();
    test_truncated_data_block_is_ignored();
    test_extension_count_beyond_data_is_safe();
    test_read_connector_rejects_path_tricks();
}
