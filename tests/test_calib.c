#include "../src/calib.h"
#include "check.h"

#include <math.h>
#include <string.h>

static bool near(float a, float b, float eps) { return fabsf(a - b) <= eps; }

static void test_color_scale_maps_nits_to_scrgb(void)
{
    /* With SDR white at 1.0 (80 nits), 80 nits is a scale of 1.0 */
    CHECK(near(calib_color_scale(80.0f, 1.0f), 1.0f, 1e-6f));
    /* SDL multiplies by the SDR white point, so it must be divided out */
    CHECK(near(calib_color_scale(203.2f, 2.54f), 1.0f, 1e-4f));
    CHECK(near(calib_color_scale(1000.0f, 2.5f), 5.0f, 1e-5f));
}

static void test_color_scale_guards_bad_white_point(void)
{
    CHECK(near(calib_color_scale(80.0f, 0.0f), 1.0f, 1e-6f));
    CHECK(near(calib_color_scale(80.0f, -3.0f), 1.0f, 1e-6f));
}

static void test_display_peak_from_sdl_properties(void)
{
    /* Values reported by Hyprland for an AOC Q27G3XMN */
    CHECK(near(calib_display_peak(2.54f, 5.69f), 1156.2f, 0.5f));
}

static void test_ranges_start_at_sensible_values(void)
{
    CHECK(near(calib_range(STEP_PEAK, 1156.0f).initial, 1156.0f, 1e-3f));
    CHECK(near(calib_range(STEP_FULLFRAME, 1000.0f).initial, 500.0f, 1e-3f));
    /* Unknown peak (SDR display or missing data) falls back to 1000 nits */
    CHECK(near(calib_range(STEP_PEAK, 0.0f).initial, 1000.0f, 1e-3f));
    CHECK(calib_range(STEP_BLACK, 1000.0f).initial < 1.0f);
    CHECK(near(calib_range(STEP_SUMMARY, 1000.0f).max, 0.0f, 1e-6f));
}

static void test_step_value_is_logarithmic_and_clamped(void)
{
    const CalibRange r = { .min = 1.0f, .max = 100.0f, .initial = 10.0f };

    CHECK(near(calib_step_value(10.0f, +1, false, r), 10.5f, 1e-4f));
    CHECK(near(calib_step_value(10.0f, +1, true, r), 10.1f, 1e-4f));
    CHECK(near(calib_step_value(10.5f, -1, false, r), 10.0f, 1e-4f));
    CHECK(near(calib_step_value(99.0f, +1, false, r), 100.0f, 1e-4f));
    CHECK(near(calib_step_value(1.01f, -1, false, r), 1.0f, 1e-4f));
}

static void test_parse_display_name_with_connector(void)
{
    char desc[64], conn[16];

    CHECK(calib_parse_display_name("AOC Q27G3XMN XLYS5JA000022 (HDMI-A-1)", desc,
                                   sizeof desc, conn, sizeof conn));
    CHECK(strcmp(desc, "AOC Q27G3XMN XLYS5JA000022") == 0);
    CHECK(strcmp(conn, "HDMI-A-1") == 0);

    /* Double space before the parenthesis, as SDL reports some panels */
    CHECK(calib_parse_display_name("AU Optronics 0x5799  (eDP-1)", desc, sizeof desc,
                                   conn, sizeof conn));
    CHECK(strcmp(desc, "AU Optronics 0x5799") == 0);
    CHECK(strcmp(conn, "eDP-1") == 0);
}

static void test_parse_display_name_without_connector(void)
{
    char desc[64], conn[16];

    CHECK(!calib_parse_display_name("Generic Monitor", desc, sizeof desc, conn, sizeof conn));
    CHECK(strcmp(desc, "Generic Monitor") == 0);
    CHECK(conn[0] == '\0');
    CHECK(!calib_parse_display_name("Odd ()", desc, sizeof desc, conn, sizeof conn));
    CHECK(!calib_parse_display_name(NULL, desc, sizeof desc, conn, sizeof conn));
}

static void test_parse_display_name_truncates(void)
{
    char desc[4], conn[4];

    calib_parse_display_name("ABCDEFG (HDMI-A-1)", desc, sizeof desc, conn, sizeof conn);
    CHECK(strcmp(desc, "ABC") == 0);
    CHECK(strcmp(conn, "HDM") == 0);
}

static void test_format_snippets(void)
{
    const CalibValues v = { .peak = 980.4f, .fullframe = 612.0f, .black = 0.0213f, .sdr_white = 220.0f };
    char buf[512];

    calib_format_hyprlang(&v, "AOC Q27G3XMN", buf, sizeof buf);
    CHECK(strstr(buf, "output = desc:AOC Q27G3XMN\n") != NULL);
    CHECK(strstr(buf, "max_luminance = 980\n") != NULL);
    CHECK(strstr(buf, "max_avg_luminance = 612\n") != NULL);
    CHECK(strstr(buf, "min_luminance = 0.0213\n") != NULL);
    CHECK(strstr(buf, "sdr_max_luminance = 220\n") != NULL);

    calib_format_lua(&v, "AOC Q27G3XMN", buf, sizeof buf);
    CHECK(strstr(buf, "hl.monitor({") != NULL);
    CHECK(strstr(buf, "\"desc:AOC Q27G3XMN\"") != NULL);
    CHECK(strstr(buf, "max_luminance     = 980,") != NULL);
}

static void test_step_titles(void)
{
    CHECK(strstr(calib_step_title(STEP_PEAK), "Peak") != NULL);
    CHECK(strcmp(calib_step_title(STEP_COUNT), "") == 0);
}

static void test_format_nits_precision(void)
{
    char buf[16];

    calib_format_nits(1049.4f, buf, sizeof buf);
    CHECK(strcmp(buf, "1049") == 0);
    calib_format_nits(42.25f, buf, sizeof buf);
    CHECK(strcmp(buf, "42.2") == 0 || strcmp(buf, "42.3") == 0);
    calib_format_nits(3.14159f, buf, sizeof buf);
    CHECK(strcmp(buf, "3.14") == 0);
    calib_format_nits(0.0512f, buf, sizeof buf);
    CHECK(strcmp(buf, "0.051") == 0);
    calib_format_nits(0.00071f, buf, sizeof buf);
    CHECK(strcmp(buf, "0.0007") == 0);
}

static void test_range_position_is_logarithmic(void)
{
    const CalibRange r = { .min = 1.0f, .max = 100.0f, .initial = 10.0f };

    CHECK(near(calib_range_position(1.0f, r), 0.0f, 1e-5f));
    CHECK(near(calib_range_position(10.0f, r), 0.5f, 1e-5f));
    CHECK(near(calib_range_position(100.0f, r), 1.0f, 1e-5f));
    CHECK(near(calib_range_position(1000.0f, r), 1.0f, 1e-5f));
    CHECK(near(calib_range_position(0.0f, r), 0.0f, 1e-5f));
    CHECK(near(calib_range_position(5.0f, (CalibRange){ 0 }), 0.0f, 1e-5f));
}

void run_calib_tests(void)
{
    test_color_scale_maps_nits_to_scrgb();
    test_color_scale_guards_bad_white_point();
    test_display_peak_from_sdl_properties();
    test_ranges_start_at_sensible_values();
    test_step_value_is_logarithmic_and_clamped();
    test_parse_display_name_with_connector();
    test_parse_display_name_without_connector();
    test_parse_display_name_truncates();
    test_format_snippets();
    test_step_titles();
    test_format_nits_precision();
    test_range_position_is_logarithmic();
}
