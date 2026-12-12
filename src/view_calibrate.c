#include "views.h"

#include <stdio.h>
#include <string.h>

#define SNIPPET_LEN 1024

static const Rgb BACKDROP = { 0.035f, 0.037f, 0.045f };

static const char *step_instructions(CalibStep step)
{
    switch (step) {
    case STEP_PEAK:
        return "Lower the value until the checkerboard in the bright square shows, "
               "then raise it until the checkerboard just disappears.";
    case STEP_FULLFRAME:
        return "Same test with the whole screen bright. Raise the value until the checkerboard just disappears.";
    case STEP_BLACK:
        return "Best in a dark room. Lower the value until the checkerboard just disappears into black.";
    case STEP_SDR_WHITE:
        return "Choose the white you find comfortable for documents and web pages: regular apps will be this bright.";
    default:
        return "";
    }
}

static void draw_progress(App *app, float x, float y)
{
    Ui *ui = &app->ui;
    const float seg_w = ui_px(ui, 34), seg_h = ui_px(ui, 4), gap = ui_px(ui, 6);
    char label[32];

    for (int i = 0; i < STEP_SUMMARY; i++) {
        const Rgb c = i < (int)app->step ? UI_ACCENT : i == (int)app->step ? UI_TEXT : UI_BORDER;
        ui_round_rect(ui, (SDL_FRect){ x + i * (seg_w + gap), y, seg_w, seg_h }, seg_h / 2, c);
    }
    snprintf(label, sizeof label, "STEP %d OF %d", (int)app->step + 1, (int)STEP_SUMMARY);
    ui_text(ui, FONT_LABEL, x + STEP_SUMMARY * (seg_w + gap) + ui_px(ui, 8),
            y + seg_h / 2 - ui_line_height(ui, FONT_LABEL) / 2, UI_ACCENT, label);
}

static void draw_value(App *app, float right, float y, float width)
{
    Ui *ui = &app->ui;
    const CalibRange range = calib_range(app->step, app_display_peak(app));
    const float value = app->values[app->step];
    char num[32], lo[32], hi[32];

    calib_format_nits(value, num, sizeof num);
    const float unit_w = ui_text_width(ui, FONT_BODY, " nits");
    const float num_w = ui_text_width(ui, FONT_VALUE, num);
    const float value_h = ui_line_height(ui, FONT_VALUE);

    ui_text(ui, FONT_VALUE, right - unit_w - num_w, y, UI_TEXT, num);
    ui_text(ui, FONT_BODY, right - unit_w, y + value_h * 0.62f, UI_TEXT_DIM, " nits");

    const float track_y = y + value_h + ui_px(ui, 10);
    ui_slider(ui, (SDL_FRect){ right - width, track_y, width, ui_px(ui, 5) }, calib_range_position(value, range));

    calib_format_nits(range.min, lo, sizeof lo);
    calib_format_nits(range.max, hi, sizeof hi);
    const float label_y = track_y + ui_px(ui, 16);
    ui_text(ui, FONT_SMALL, right - width, label_y, UI_TEXT_FAINT, lo);
    ui_text(ui, FONT_SMALL, right - ui_text_width(ui, FONT_SMALL, hi), label_y, UI_TEXT_FAINT, hi);
}

void view_step_panel(App *app, const Canvas *c)
{
    static const KeyHint HINTS[] = {
        { "\xE2\x86\x91\xE2\x86\x93", "Adjust" }, { "Shift", "Fine" }, { "Enter", "Next" },
        { "Backspace", "Back" }, { "R", "Reset" }, { "H", "Hide" }, { "Esc", "Quit" },
    };
    Ui *ui = &app->ui;
    const float pad = ui_px(ui, 28);
    const float w = SDL_min(ui_px(ui, 1180), c->width - 2 * ui_px(ui, 48));
    const float value_w = ui_px(ui, 330);
    const float text_w = w - 2 * pad - value_w - ui_px(ui, 48);
    const char *instructions = step_instructions(app->step);
    const float text_h = ui_measure_wrapped(ui, FONT_BODY, text_w, instructions);
    const float key_h = ui_line_height(ui, FONT_KEY) + ui_px(ui, 6);
    const float header_h = ui_px(ui, 26) + ui_line_height(ui, FONT_HEADING) + ui_px(ui, 6);
    const float h = SDL_max(ui_px(ui, 214), 2 * pad + header_h + text_h + ui_px(ui, 20) + key_h);
    const SDL_FRect panel = { (c->width - w) / 2, c->height - h - ui_px(ui, 36), w, h };

    /* No panel fill during the black test: a lit surface would bloom. */
    if (app->step != STEP_BLACK)
        ui_round_frame(ui, panel, ui_px(ui, 18), SDL_max(ui_px(ui, 1), 1.0f), UI_BORDER, UI_SURFACE);

    float y = panel.y + pad;
    draw_progress(app, panel.x + pad, y + ui_px(ui, 6));
    y += ui_px(ui, 26);
    ui_text(ui, FONT_HEADING, panel.x + pad, y, UI_TEXT, calib_step_title(app->step));
    y += ui_line_height(ui, FONT_HEADING) + ui_px(ui, 6);
    ui_text_wrapped(ui, FONT_BODY, panel.x + pad, y, text_w, UI_TEXT_DIM, instructions);

    if (app->started[app->step])
        draw_value(app, panel.x + w - pad, panel.y + pad - ui_px(ui, 8), value_w);

    const float keys_y = panel.y + h - pad - key_h;
    view_key_row(app, panel.x + pad, keys_y, HINTS, SDL_arraysize(HINTS));
}

typedef struct {
    const char *label;
    const char *key;
    float value;
} Tile;

static void draw_tile(App *app, SDL_FRect r, const Tile *t)
{
    Ui *ui = &app->ui;
    const float pad = ui_px(ui, 20);
    char num[32];

    ui_round_frame(ui, r, ui_px(ui, 14), SDL_max(ui_px(ui, 1), 1.0f), UI_BORDER, UI_SURFACE);
    ui_text(ui, FONT_LABEL, r.x + pad, r.y + pad, UI_TEXT_DIM, t->label);
    calib_format_nits(t->value, num, sizeof num);
    const float y = r.y + pad + ui_line_height(ui, FONT_LABEL) + ui_px(ui, 6);
    const float nw = ui_text(ui, FONT_TITLE, r.x + pad, y, UI_TEXT, num);
    ui_text(ui, FONT_BODY, r.x + pad + nw + ui_px(ui, 6), y + ui_line_height(ui, FONT_TITLE) * 0.42f, UI_TEXT_DIM, "nits");
    ui_text(ui, FONT_MONO, r.x + pad, r.y + r.h - pad - ui_line_height(ui, FONT_MONO), UI_ACCENT, t->key);
}

static void draw_tabs(App *app, float x, float y)
{
    Ui *ui = &app->ui;
    const char *names[2] = { "hyprland.lua", "hyprland.conf" };

    for (int i = 0; i < 2; i++) {
        const bool active = (i == 0) == app->lua_format;
        if (active)
            x += ui_badge(ui, x, y, UI_ACCENT, names[i]) + ui_px(ui, 10);
        else
            x += ui_text(ui, FONT_LABEL, x + ui_px(ui, 12), y + ui_px(ui, 5), UI_TEXT_FAINT, names[i]) + ui_px(ui, 34);
    }
}

static void draw_snippet(App *app, SDL_FRect r)
{
    Ui *ui = &app->ui;
    const float pad = ui_px(ui, 24);
    const CalibValues v = app_values(app);
    char text[SNIPPET_LEN];

    ui_round_frame(ui, r, ui_px(ui, 14), SDL_max(ui_px(ui, 1), 1.0f), UI_BORDER, (Rgb){ 0.05f, 0.055f, 0.065f });
    draw_tabs(app, r.x + pad, r.y + pad * 0.7f);
    if (app->lua_format)
        calib_format_lua(&v, app->desc, text, sizeof text);
    else
        calib_format_hyprlang(&v, app->desc, text, sizeof text);

    float y = r.y + pad * 0.7f + ui_line_height(ui, FONT_LABEL) + ui_px(ui, 28);
    char *save = NULL;
    for (char *ln = strtok_r(text, "\n", &save); ln; ln = strtok_r(NULL, "\n", &save)) {
        ui_text(ui, FONT_MONO, r.x + pad, y, UI_TEXT, ln);
        y += ui_line_height(ui, FONT_MONO) * 1.25f;
    }
}

void view_summary(App *app, const Canvas *c)
{
    static const KeyHint HINTS[] = {
        { "S", "Save file" }, { "C", "Copy" }, { "Tab", "Switch format" },
        { "Backspace", "Back" }, { "Esc", "Quit" },
    };
    Ui *ui = &app->ui;
    const CalibValues v = app_values(app);
    const Tile tiles[4] = {
        { "PEAK", "max_luminance", v.peak },
        { "FULL SCREEN", "max_avg_luminance", v.fullframe },
        { "BLACK", "min_luminance", v.black },
        { "SDR WHITE", "sdr_max_luminance", v.sdr_white },
    };
    const float w = SDL_min(ui_px(ui, 1180), c->width - 2 * ui_px(ui, 64));
    const float x = (c->width - w) / 2, gap = ui_px(ui, 16);
    const float tile_w = (w - 3 * gap) / 4, tile_h = ui_px(ui, 150);
    char sub[400];
    float y = c->height * 0.08f;

    ui_rect(ui, (SDL_FRect){ 0, 0, c->width, c->height }, BACKDROP);
    ui_text(ui, FONT_LABEL, x, y, UI_ACCENT, "CALIBRATION COMPLETE");
    y += ui_line_height(ui, FONT_LABEL) + ui_px(ui, 6);
    ui_text(ui, FONT_TITLE, x, y, UI_TEXT, "Your HDR settings");
    y += ui_line_height(ui, FONT_TITLE);
    snprintf(sub, sizeof sub, "%s  \xC2\xB7  %s  \xC2\xB7  merge these keys into the monitor's existing rule",
             app->desc, app->connector);
    ui_text(ui, FONT_BODY, x, y, UI_TEXT_DIM, sub);
    y += ui_line_height(ui, FONT_BODY) + ui_px(ui, 32);

    for (int i = 0; i < 4; i++)
        draw_tile(app, (SDL_FRect){ x + i * (tile_w + gap), y, tile_w, tile_h }, &tiles[i]);
    y += tile_h + gap * 1.5f;

    const float keys_y = c->height - ui_px(ui, 64);
    draw_snippet(app, (SDL_FRect){ x, y, w, SDL_min(ui_px(ui, 330), keys_y - y - ui_px(ui, 80)) });
    view_key_row(app, (c->width - view_key_row_width(app, HINTS, SDL_arraysize(HINTS))) / 2, keys_y,
                 HINTS, SDL_arraysize(HINTS));
    view_status(app, c, keys_y - ui_px(ui, 60));
}

void view_no_hdr(App *app, const Canvas *c)
{
    static const KeyHint HINTS[] = { { "Backspace", "Choose a display" }, { "Esc", "Quit" } };
    Ui *ui = &app->ui;
    const float w = SDL_min(ui_px(ui, 760), c->width - 2 * ui_px(ui, 48));
    const float pad = ui_px(ui, 32);
    const SDL_FRect r = { (c->width - w) / 2, c->height * 0.32f, w, ui_px(ui, 230) };
    char title[200];

    ui_rect(ui, (SDL_FRect){ 0, 0, c->width, c->height }, BACKDROP);
    ui_round_frame(ui, r, ui_px(ui, 18), SDL_max(ui_px(ui, 1), 1.0f), UI_BORDER, UI_SURFACE);
    snprintf(title, sizeof title, "HDR is off on %s", app->desc[0] ? app->desc : "this display");
    ui_badge(ui, r.x + pad, r.y + pad, UI_WARN, "WAITING FOR HDR");
    ui_text(ui, FONT_HEADING, r.x + pad, r.y + pad + ui_px(ui, 40), UI_TEXT, title);
    ui_text_wrapped(ui, FONT_BODY, r.x + pad, r.y + pad + ui_px(ui, 84), w - 2 * pad, UI_TEXT_DIM,
                    "The window is not on an HDR output. Turn HDR on in your compositor "
                    "(Hyprland: cm = hdr, bitdepth = 10): the test resumes by itself.");
    view_key_row(app, (c->width - view_key_row_width(app, HINTS, 2)) / 2, r.y + r.h + ui_px(ui, 32), HINTS, 2);
}
