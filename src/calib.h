/* Pure calibration logic: no SDL, no I/O, unit-tested in tests/test_calib.c */
#ifndef LUMEN_CALIB_H
#define LUMEN_CALIB_H

#include <stdbool.h>
#include <stddef.h>

/* In scRGB (extended linear sRGB), 1.0 is defined as 80 cd/m2. */
#define SCRGB_UNIT_NITS 80.0f

/* Signal sent to the surround of the peak tests: the compositor clips it to
 * the display's advertised maximum, which is exactly what we want. */
#define PQ_MAX_NITS 10000.0f

typedef enum {
    STEP_PEAK,       /* max_luminance: small window highlights          */
    STEP_FULLFRAME,  /* max_avg_luminance: full-screen brightness        */
    STEP_BLACK,      /* min_luminance: darkest distinguishable level     */
    STEP_SDR_WHITE,  /* sdr_max_luminance: paper white for SDR apps      */
    STEP_SUMMARY,
    STEP_COUNT
} CalibStep;

typedef struct {
    float min;
    float max;
    float initial;
} CalibRange;

typedef struct {
    float peak;
    float fullframe;
    float black;
    float sdr_white;
} CalibValues;

/* Renderer color scale that makes a linear 1.0 draw color come out at `nits`.
 * SDL multiplies draw colors by the window's SDR white point (in scRGB units),
 * so it has to be divided back out. */
float calib_color_scale(float nits, float sdr_white_point);

/* Peak luminance the compositor advertises, from SDL's window properties. */
float calib_display_peak(float sdr_white_point, float hdr_headroom);

/* Valid range and starting value for a step, given the advertised peak. */
CalibRange calib_range(CalibStep step, float display_peak);

/* Next value after a key press: logarithmic steps, clamped to the range.
 * direction is +1 or -1; fine selects the small step. */
float calib_step_value(float value, int direction, bool fine, CalibRange range);

/* Splits SDL's display name "AOC Q27G3XMN SERIAL (HDMI-A-1)" into the
 * description and the connector. Returns false if there is no connector. */
bool calib_parse_display_name(const char *name, char *desc, size_t desc_len,
                              char *connector, size_t connector_len);

/* Config snippets for Hyprland. Return the length written (like snprintf). */
int calib_format_hyprlang(const CalibValues *v, const char *desc, char *buf, size_t len);
int calib_format_lua(const CalibValues *v, const char *desc, char *buf, size_t len);

const char *calib_step_title(CalibStep step);

/* Luminance with a precision that suits its magnitude: "1049", "3.14", "0.051". */
void calib_format_nits(float nits, char *buf, size_t len);

/* Where value sits in the range on a log scale, 0..1 (for the slider). */
float calib_range_position(float value, CalibRange range);

#endif
