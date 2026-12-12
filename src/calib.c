#include "calib.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define STEP_COARSE 1.05f
#define STEP_FINE   1.01f

float calib_color_scale(float nits, float sdr_white_point)
{
    if (sdr_white_point <= 0.0f)
        sdr_white_point = 1.0f;
    return nits / (SCRGB_UNIT_NITS * sdr_white_point);
}

float calib_display_peak(float sdr_white_point, float hdr_headroom)
{
    return SCRGB_UNIT_NITS * sdr_white_point * hdr_headroom;
}

CalibRange calib_range(CalibStep step, float display_peak)
{
    const float peak = display_peak > 100.0f ? display_peak : 1000.0f;

    switch (step) {
    case STEP_PEAK:
        return (CalibRange){ .min = 100.0f, .max = PQ_MAX_NITS, .initial = peak };
    case STEP_FULLFRAME:
        return (CalibRange){ .min = 50.0f, .max = PQ_MAX_NITS, .initial = peak * 0.5f };
    case STEP_BLACK:
        return (CalibRange){ .min = 0.0005f, .max = 5.0f, .initial = 0.05f };
    case STEP_SDR_WHITE:
        return (CalibRange){ .min = 80.0f, .max = 800.0f, .initial = 203.0f };
    default:
        return (CalibRange){ .min = 0.0f, .max = 0.0f, .initial = 0.0f };
    }
}

float calib_step_value(float value, int direction, bool fine, CalibRange range)
{
    const float factor = fine ? STEP_FINE : STEP_COARSE;
    const float next = direction > 0 ? value * factor : value / factor;

    return fminf(fmaxf(next, range.min), range.max);
}

static void copy_trimmed(char *dst, size_t dst_len, const char *src, size_t n)
{
    while (n > 0 && src[n - 1] == ' ')
        n--;
    if (n >= dst_len)
        n = dst_len - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

bool calib_parse_display_name(const char *name, char *desc, size_t desc_len,
                              char *connector, size_t connector_len)
{
    if (!name || desc_len == 0 || connector_len == 0)
        return false;

    const char *open = strrchr(name, '(');
    const char *close = open ? strchr(open, ')') : NULL;

    if (!open || !close || close == open + 1) {
        copy_trimmed(desc, desc_len, name, strlen(name));
        connector[0] = '\0';
        return false;
    }
    copy_trimmed(desc, desc_len, name, (size_t)(open - name));
    copy_trimmed(connector, connector_len, open + 1, (size_t)(close - open - 1));
    return true;
}

int calib_format_hyprlang(const CalibValues *v, const char *desc, char *buf, size_t len)
{
    return snprintf(buf, len,
                    "monitorv2 {\n"
                    "    output = desc:%s\n"
                    "    min_luminance = %.4g\n"
                    "    max_luminance = %.0f\n"
                    "    max_avg_luminance = %.0f\n"
                    "    sdr_max_luminance = %.0f\n"
                    "}\n",
                    desc, v->black, v->peak, v->fullframe, v->sdr_white);
}

int calib_format_lua(const CalibValues *v, const char *desc, char *buf, size_t len)
{
    return snprintf(buf, len,
                    "hl.monitor({\n"
                    "    output            = \"desc:%s\",\n"
                    "    min_luminance     = %.4g,\n"
                    "    max_luminance     = %.0f,\n"
                    "    max_avg_luminance = %.0f,\n"
                    "    sdr_max_luminance = %.0f,\n"
                    "})\n",
                    desc, v->black, v->peak, v->fullframe, v->sdr_white);
}

const char *calib_step_title(CalibStep step)
{
    static const char *const titles[STEP_COUNT] = {
        [STEP_PEAK] = "Peak brightness",
        [STEP_FULLFRAME] = "Full-screen brightness",
        [STEP_BLACK] = "Black level",
        [STEP_SDR_WHITE] = "SDR white",
        [STEP_SUMMARY] = "Result",
    };
    return (step >= 0 && step < STEP_COUNT) ? titles[step] : "";
}

void calib_format_nits(float nits, char *buf, size_t len)
{
    if (nits >= 100.0f)
        snprintf(buf, len, "%.0f", nits);
    else if (nits >= 10.0f)
        snprintf(buf, len, "%.1f", nits);
    else if (nits >= 1.0f)
        snprintf(buf, len, "%.2f", nits);
    else if (nits >= 0.01f)
        snprintf(buf, len, "%.3f", nits);
    else
        snprintf(buf, len, "%.4f", nits);
}

float calib_range_position(float value, CalibRange range)
{
    if (range.min <= 0.0f || range.max <= range.min || value <= range.min)
        return 0.0f;
    if (value >= range.max)
        return 1.0f;
    return logf(value / range.min) / logf(range.max / range.min);
}
