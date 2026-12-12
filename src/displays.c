#include "displays.h"
#include "calib.h"
#include "i18n.h"

#include <stdio.h>
#include <string.h>

static DisplayInfo describe(SDL_DisplayID id)
{
    DisplayInfo d = { .id = id };
    const char *name = SDL_GetDisplayName(id);
    const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(id);
    unsigned char edid[EDID_MAX_SIZE];

    calib_parse_display_name(name ? name : "Unknown display", d.desc, sizeof d.desc,
                             d.connector, sizeof d.connector);
    if (mode) {
        d.width = mode->w;
        d.height = mode->h;
        d.refresh = mode->refresh_rate;
    }
    d.hdr_on = SDL_GetBooleanProperty(SDL_GetDisplayProperties(id), SDL_PROP_DISPLAY_HDR_ENABLED_BOOLEAN, false);

    const size_t len = d.connector[0] ? edid_read_connector(d.connector, edid, sizeof edid) : 0;
    char serial[16], full[sizeof d.desc];
    if (edid_parse_serial(edid, len, serial, sizeof serial)) {
        snprintf(full, sizeof full, "%s", d.desc);
        edid_strip_serial(full, serial, d.desc, sizeof d.desc);
    }
    d.edid = edid_parse_hdr(edid, len);
    d.support = edid_classify(d.hdr_on, &d.edid);
    return d;
}

int displays_scan(DisplayInfo *out, int max)
{
    int count = 0;
    SDL_DisplayID *ids = SDL_GetDisplays(&count);

    if (!ids)
        return 0;
    if (count > max)
        count = max;
    for (int i = 0; i < count; i++)
        out[i] = describe(ids[i]);
    SDL_free(ids);
    return count;
}

static void append(char *buf, size_t len, const char *text)
{
    const size_t used = strlen(buf);

    if (used + 1 < len)
        snprintf(buf + used, len - used, "%s%s", used ? "  \xC2\xB7  " : "", text);
}

void displays_describe_edid(const DisplayInfo *d, char *buf, size_t len)
{
    char nits[32];

    buf[0] = '\0';
    if (!d->edid.valid) {
        snprintf(buf, len, "%s", tr(S_EDID_NONE));
        return;
    }
    if (!d->edid.hdr_block) {
        snprintf(buf, len, "%s", tr(S_EDID_NO_HDR));
        return;
    }
    if (d->edid.pq)
        append(buf, len, "HDR10");
    if (d->edid.hlg)
        append(buf, len, "HLG");
    if (d->edid.bt2020)
        append(buf, len, "BT.2020");
    if (d->edid.max_nits > 0.0f) {
        char peak[96];
        calib_format_nits(d->edid.max_nits, nits, sizeof nits);
        snprintf(peak, sizeof peak, tr(S_EDID_PEAK), nits);
        append(buf, len, peak);
    }
}
