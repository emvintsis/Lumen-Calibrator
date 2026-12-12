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

static float hint_width(App *app, const KeyHint *h)
{
    Ui *ui = &app->ui;
    const float key_w = SDL_max(ui_text_width(ui, FONT_KEY, h->key) + ui_px(ui, 16), ui_px(ui, 26));

    return key_w + ui_px(ui, 8) + ui_text_width(ui, FONT_SMALL, tr(h->label));
}

void view_key_row(App *app, float x, float y, float max_width, bool centered, const KeyHint *hints, int count)
{
    const float gap = ui_px(&app->ui, KEY_GAP_PX);
    float width = 0;
    int shown = 0;

    for (; shown < count; shown++) {
        const float next = width + (shown ? gap : 0) + hint_width(app, &hints[shown]);
        if (next > max_width)
            break;
        width = next;
    }
    if (centered)
        x -= width / 2;
    for (int i = 0; i < shown; i++)
        x += ui_key_hint(&app->ui, x, y, hints[i].key, tr(hints[i].label)) + gap;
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
    case HDR_ACTIVE: *color = UI_GOOD; *text = tr(S_BADGE_ON); break;
    case HDR_AVAILABLE: *color = UI_WARN; *text = tr(S_BADGE_OFF); break;
    case HDR_UNSUPPORTED: *color = UI_BAD; *text = tr(S_BADGE_SDR); break;
    default: *color = UI_BAD; *text = tr(S_BADGE_UNKNOWN); break;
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
    case HDR_ACTIVE: color = UI_GOOD; title = tr(S_ADV_READY_T); body = tr(S_ADV_READY_B); break;
    case HDR_AVAILABLE: color = UI_WARN; title = tr(S_ADV_OFF_T); body = tr(S_ADV_OFF_B); break;
    case HDR_UNSUPPORTED: color = UI_BAD; title = tr(S_ADV_SDR_T); body = tr(S_ADV_SDR_B); break;
    default: color = UI_BAD; title = tr(S_ADV_UNK_T); body = tr(S_ADV_UNK_B); break;
    }
    ui_round_rect(ui, (SDL_FRect){ x, y, ui_px(ui, 4), ui_px(ui, 52) }, ui_px(ui, 2), color);
    ui_text(ui, FONT_BODY, x + ui_px(ui, 18), y, color, title);
    ui_text_wrapped(ui, FONT_SMALL, x + ui_px(ui, 18), y + ui_line_height(ui, FONT_BODY) + ui_px(ui, 4),
                    w - ui_px(ui, 18), UI_TEXT_DIM, body);
}

void view_select(App *app, const Canvas *c)
{
    static const KeyHint HINTS[] = {
        { "Enter", S_KEY_CALIBRATE }, { "\xE2\x86\x91\xE2\x86\x93", S_KEY_CHOOSE }, { "Esc", S_KEY_QUIT },
        { "L", S_KEY_LANGUAGE }, { "R", S_KEY_RESCAN }, { "F", S_KEY_FULLSCREEN },
    };
    Ui *ui = &app->ui;
    const SelectLayout l = select_layout(app, c->width, c->height);
    float y = c->height * 0.11f;

    ui_rect(ui, (SDL_FRect){ 0, 0, c->width, c->height }, (Rgb){ 0.035f, 0.037f, 0.045f });
    char tagline[96];
    snprintf(tagline, sizeof tagline, "LUMEN  \xC2\xB7  %s", tr(S_TAGLINE));
    ui_text(ui, FONT_LABEL, l.x, y - ui_px(ui, 26), UI_ACCENT, tagline);
    ui_text(ui, FONT_SMALL, l.x + l.w - ui_text_width(ui, FONT_SMALL, tr(S_LANG_NAME)), y - ui_px(ui, 28),
            UI_TEXT_FAINT, tr(S_LANG_NAME));
    ui_text(ui, FONT_TITLE, l.x, y, UI_TEXT, tr(S_SELECT_TITLE));
    y += ui_line_height(ui, FONT_TITLE) + ui_px(ui, 8);
    ui_text(ui, FONT_BODY, l.x, y, UI_TEXT_DIM, tr(S_SELECT_SUBTITLE));

    if (app->display_count == 0)
        ui_text(ui, FONT_BODY, l.x, l.y, UI_TEXT_DIM, tr(S_NO_DISPLAY));
    for (int i = 0; i < app->display_count; i++)
        draw_card(app, &app->displays[i], card_rect(&l, i), i == app->selected);

    if (app->display_count > 0) {
        const SDL_FRect last = card_rect(&l, app->display_count - 1);
        draw_advice(app, &app->displays[app->selected], l.x, last.y + last.h + ui_px(ui, 32), l.w);
    }

    const float row_y = c->height - ui_px(ui, 64);
    view_key_row(app, c->width / 2, row_y, c->width - 2 * ui_px(ui, 48), true, HINTS, SDL_arraysize(HINTS));
    view_status(app, c, row_y - ui_px(ui, 64));
}
