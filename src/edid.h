/* HDR capabilities from a display's EDID (CTA-861 extension blocks). */
#ifndef LUMEN_EDID_H
#define LUMEN_EDID_H

#include <stdbool.h>
#include <stddef.h>

#define EDID_MAX_SIZE 4096

typedef struct {
    bool valid;      /* a well-formed EDID was parsed                 */
    bool hdr_block;  /* it has an HDR Static Metadata Data Block      */
    bool pq;         /* SMPTE ST 2084 (HDR10) EOTF                    */
    bool hlg;        /* Hybrid Log-Gamma EOTF                         */
    bool bt2020;     /* BT.2020 RGB or YCC colorimetry                */
    float max_nits;      /* desired content max luminance, 0 if absent */
    float max_avg_nits;  /* desired max frame-average luminance        */
    float min_nits;      /* desired content min luminance              */
} EdidHdrInfo;

typedef enum {
    HDR_ACTIVE,       /* the compositor drives this display in HDR      */
    HDR_AVAILABLE,    /* the display supports HDR, but it is off        */
    HDR_UNSUPPORTED,  /* the EDID does not advertise HDR10              */
    HDR_UNKNOWN,      /* no readable EDID                               */
} HdrSupport;

EdidHdrInfo edid_parse_hdr(const unsigned char *data, size_t len);

HdrSupport edid_classify(bool compositor_hdr, const EdidHdrInfo *info);

/* The serial number text descriptor (tag 0xFF) of the base block.
 * Returns false if there is none. */
bool edid_parse_serial(const unsigned char *data, size_t len, char *out, size_t out_len);

/* desc without a trailing " <serial>": "AOC Q27G3XMN XLYS5JA000022" ->
 * "AOC Q27G3XMN". Shorter to read, and a config rule matching it works for
 * any unit of that model. Copies desc unchanged when it does not end so. */
void edid_strip_serial(const char *desc, const char *serial, char *out, size_t out_len);

/* Reads /sys/class/drm/card*-<connector>/edid. Returns the byte count, 0 on failure. */
size_t edid_read_connector(const char *connector, unsigned char *buf, size_t cap);

#endif
