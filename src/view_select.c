#include "views.h"

#include <stdio.h>

#define KEY_GAP_PX 28.0f

typedef struct {
    float x, y, w;   /* list column */
    float card_h, gap;
} SelectLayout;

static SelectLayout select_layout(App *app, float width, float height)
{
    Ui *ui = &app->ui;
    const float w = SDL_min(ui_px(ui, 980), width - 2 * ui_px(ui, 64));

    return (SelectLayout){
        .x = (width - w) / 2,
        .y = height * 0.11f + ui_line_height(ui, FONT_TITLE) + ui_line_height(ui, FONT_BODY) + ui_px(ui, 44),
        .w = w,
        .card_h = ui_px(ui, 112),
        .gap = ui_px(ui, 14),
    };
}

static SDL_FRect card_rect(const SelectLayout *l, int i)
{
    return (SDL_FRect){ l->x, l->y + i * (l->card_h + l->gap), l->w, l->card_h };
}

int view_select_hit(App *app, float x, float y)
{
    int w = 0, h = 0;

    SDL_GetCurrentRenderOutputSize(app->renderer, &w, &h);
    const SelectLayout l = select_layout(app, (float)w, (float)h);
    for (int i = 0; i < app->display_count; i++) {
        const SDL_FRect r = card_rect(&l, i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
            return i;
    }
    return -1;
}

float view_key_row_width(App *app, const KeyHint *hints, int count)
{
    Ui *ui = &app->ui;
    float w = 0;

    for (int i = 0; i < count; i++) {
        const float key_w = SDL_max(ui_text_width(ui, FONT_KEY, hints[i].key) + ui_px(ui, 16), ui_px(ui, 26));
        w += key_w + ui_px(ui, 8) + ui_text_width(ui, FONT_SMALL, hints[i].label) + (i + 1 < count ? ui_px(ui, KEY_GAP_PX) : 0);
    }
    return w;
}

void view_key_row(App *app, float x, float y, const KeyHint *hints, int count)
{
    for (int i = 0; i < count; i++)
        x += ui_key_hint(&app->ui, x, y, hints[i].key, hints[i].label) + ui_px(&app->ui, KEY_GAP_PX);
}

void view_status(App *app, const Canvas *c, float y)
{
    Ui *ui = &app->ui;

    if (SDL_GetTicks() >= app->status_until || !app->status[0])
        return;
    const float pad = ui_px(ui, 14);
    const float w = ui_text_width(ui, FONT_SMALL, app->status) + 2 * pad;
    const float h = ui_line_height(ui, FONT_SMALL) + pad;
    const SDL_FRect r = { (c->width - w) / 2, y, w, h };

    ui_round_frame(ui, r, h / 2, SDL_max(ui_px(ui, 1), 1.0f), UI_ACCENT, UI_SURFACE_HI);
    ui_text(ui, FONT_SMALL, r.x + pad, r.y + pad / 2, UI_TEXT, app->status);
}

static void badge_for(HdrSupport s, Rgb *color, const char **text)
{
    switch (s) {
    case HDR_ACTIVE: *color = UI_GOOD; *text = "HDR ON"; break;
    case HDR_AVAILABLE: *color = UI_WARN; *text = "HDR OFF"; break;
    case HDR_UNSUPPORTED: *color = UI_BAD; *text = "SDR ONLY"; break;
    default: *color = UI_BAD; *text = "UNKNOWN"; break;
    }
}

static void draw_card(App *app, const DisplayInfo *d, SDL_FRect r, bool selected)
{
    Ui *ui = &app->ui;
    const float pad = ui_px(ui, 24);
    char meta[160], edid[200];
    Rgb badge_color;
    const char *badge_text;

    ui_round_frame(ui, r, ui_px(ui, 14), selected ? ui_px(ui, 2) : SDL_max(ui_px(ui, 1), 1.0f),
                   selected ? UI_ACCENT : UI_BORDER, selected ? UI_SURFACE_HI : UI_SURFACE);

    snprintf(meta, sizeof meta, "%s  \xC2\xB7  %d \xC3\x97 %d  \xC2\xB7  %.0f Hz",
             d->connector[0] ? d->connector : "?", d->width, d->height, d->refresh);
    displays_describe_edid(d, edid, sizeof edid);

    float y = r.y + pad * 0.8f;
    ui_text(ui, FONT_HEADING, r.x + pad, y, UI_TEXT, d->desc);
    y += ui_line_height(ui, FONT_HEADING) + ui_px(ui, 4);
    ui_text(ui, FONT_SMALL, r.x + pad, y, UI_TEXT_DIM, meta);
    y += ui_line_height(ui, FONT_SMALL) + ui_px(ui, 2);
    ui_text(ui, FONT_SMALL, r.x + pad, y, UI_TEXT_FAINT, edid);

    badge_for(d->support, &badge_color, &badge_text);
    const float bw = ui_text_width(ui, FONT_LABEL, badge_text) + ui_px(ui, 24);
    ui_badge(ui, r.x + r.w - pad - bw, r.y + pad * 0.8f, badge_color, badge_text);
}

static void draw_advice(App *app, const DisplayInfo *d, float x, float y, float w)
{
    Ui *ui = &app->ui;
    const char *title, *body;
    Rgb color;

    switch (d->support) {
    case HDR_ACTIVE:
        color = UI_GOOD;
        title = "Ready to calibrate";
        body = "HDR is on for this display. Press Enter to start.";
        break;
    case HDR_AVAILABLE:
        color = UI_WARN;
        title = "This display supports HDR, but it is turned off";
        body = "On Hyprland, add  cm = hdr  and  bitdepth = 10  to this monitor's rule. "
               "The list refreshes on its own once HDR is on.";
        break;
    case HDR_UNSUPPORTED:
        color = UI_BAD;
        title = "No HDR support";
        body = "The display's EDID does not advertise HDR10 (SMPTE ST 2084), so it cannot be calibrated here.";
        break;
    default:
        color = UI_BAD;
        title = "HDR support unknown";
        body = "This display's EDID could not be read and the compositor reports HDR as off.";
        break;
    }
    ui_round_rect(ui, (SDL_FRect){ x, y, ui_px(ui, 4), ui_px(ui, 52) }, ui_px(ui, 2), color);
    ui_text(ui, FONT_BODY, x + ui_px(ui, 18), y, color, title);
    ui_text_wrapped(ui, FONT_SMALL, x + ui_px(ui, 18), y + ui_line_height(ui, FONT_BODY) + ui_px(ui, 4),
                    w - ui_px(ui, 18), UI_TEXT_DIM, body);
}

void view_select(App *app, const Canvas *c)
{
    static const KeyHint HINTS[] = {
        { "\xE2\x86\x91\xE2\x86\x93", "Choose display" }, { "Enter", "Calibrate" },
        { "R", "Rescan" }, { "F", "Fullscreen" }, { "Esc", "Quit" },
    };
    Ui *ui = &app->ui;
    const SelectLayout l = select_layout(app, c->width, c->height);
    float y = c->height * 0.11f;

    ui_rect(ui, (SDL_FRect){ 0, 0, c->width, c->height }, (Rgb){ 0.035f, 0.037f, 0.045f });
    ui_text(ui, FONT_LABEL, l.x, y - ui_px(ui, 26), UI_ACCENT, "LUMEN  ·  HDR CALIBRATION");
    ui_text(ui, FONT_TITLE, l.x, y, UI_TEXT, "Choose a display");
    y += ui_line_height(ui, FONT_TITLE);
    ui_text(ui, FONT_BODY, l.x, y, UI_TEXT_DIM, "Each display is checked for HDR support before calibration.");

    if (app->display_count == 0)
        ui_text(ui, FONT_BODY, l.x, l.y, UI_TEXT_DIM, "No display found.");
    for (int i = 0; i < app->display_count; i++)
        draw_card(app, &app->displays[i], card_rect(&l, i), i == app->selected);

    if (app->display_count > 0) {
        const SDL_FRect last = card_rect(&l, app->display_count - 1);
        draw_advice(app, &app->displays[app->selected], l.x, last.y + last.h + ui_px(ui, 32), l.w);
    }

    const float row_y = c->height - ui_px(ui, 64);
    view_key_row(app, (c->width - view_key_row_width(app, HINTS, SDL_arraysize(HINTS))) / 2, row_y,
                 HINTS, SDL_arraysize(HINTS));
    view_status(app, c, row_y - ui_px(ui, 64));
}
