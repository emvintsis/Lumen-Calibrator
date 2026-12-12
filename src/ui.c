#include "ui.h"
#include "fonts.h"

#include <math.h>

#define CORNER_SEGMENTS 8
#define PI_F            3.14159265f
#define FONT_UNIT_STEP  0.1f  /* reopen fonts only on meaningful size changes */

const Rgb UI_TEXT = { 0.93f, 0.94f, 0.96f };
const Rgb UI_TEXT_DIM = { 0.62f, 0.65f, 0.70f };
const Rgb UI_TEXT_FAINT = { 0.40f, 0.42f, 0.47f };
const Rgb UI_ACCENT = { 0.36f, 0.78f, 0.97f };
const Rgb UI_SURFACE = { 0.075f, 0.08f, 0.095f };
const Rgb UI_SURFACE_HI = { 0.12f, 0.13f, 0.15f };
const Rgb UI_BORDER = { 0.20f, 0.21f, 0.24f };
const Rgb UI_GOOD = { 0.30f, 0.85f, 0.52f };
const Rgb UI_WARN = { 0.98f, 0.73f, 0.27f };
const Rgb UI_BAD = { 0.55f, 0.57f, 0.62f };

typedef struct {
    FontFace face;
    float size;  /* pixels at 1080p */
} FontSpec;

static const FontSpec FONT_SPECS[FONT_COUNT] = {
    [FONT_TITLE] = { FACE_SEMIBOLD, 46.0f },
    [FONT_HEADING] = { FACE_SEMIBOLD, 27.0f },
    [FONT_BODY] = { FACE_REGULAR, 20.0f },
    [FONT_SMALL] = { FACE_REGULAR, 16.5f },
    [FONT_LABEL] = { FACE_SEMIBOLD, 13.5f },
    [FONT_VALUE] = { FACE_SEMIBOLD, 60.0f },
    [FONT_MONO] = { FACE_MONO, 18.0f },
    [FONT_KEY] = { FACE_SEMIBOLD, 14.0f },
};

static void close_fonts(Ui *ui)
{
    /* Main fonts first: they reference their fallbacks. */
    for (int i = 0; i < FONT_COUNT; i++) {
        if (ui->fonts[i])
            TTF_CloseFont(ui->fonts[i]);
        ui->fonts[i] = NULL;
    }
    for (int i = 0; i < FONT_COUNT; i++) {
        if (ui->fallbacks[i])
            TTF_CloseFont(ui->fallbacks[i]);
        ui->fallbacks[i] = NULL;
    }
}

static TTF_Font *open_face(FontFace face, float size)
{
    const FontData fd = font_data(face);
    SDL_IOStream *io = SDL_IOFromConstMem(fd.data, fd.size);

    return io ? TTF_OpenFontIO(io, true, size) : NULL;
}

static bool open_fonts(Ui *ui, float unit)
{
    close_fonts(ui);
    for (int i = 0; i < FONT_COUNT; i++) {
        const float size = FONT_SPECS[i].size * unit;
        const FontFace cjk = FONT_SPECS[i].face == FACE_SEMIBOLD ? FACE_CJK_BOLD : FACE_CJK_REGULAR;

        ui->fonts[i] = open_face(FONT_SPECS[i].face, size);
        ui->fallbacks[i] = open_face(cjk, size);
        if (!ui->fonts[i] || !ui->fallbacks[i] || !TTF_AddFallbackFont(ui->fonts[i], ui->fallbacks[i]))
            return false;
    }
    ui->font_unit = unit;
    return true;
}

bool ui_init(Ui *ui, SDL_Renderer *renderer)
{
    *ui = (Ui){ .renderer = renderer, .unit = 1.0f, .level = 1.0f };
    if (!TTF_Init())
        return false;
    ui->engine = TTF_CreateRendererTextEngine(renderer);
    return ui->engine && open_fonts(ui, 1.0f);
}

void ui_destroy(Ui *ui)
{
    close_fonts(ui);
    if (ui->engine)
        TTF_DestroyRendererTextEngine(ui->engine);
    ui->engine = NULL;
    TTF_Quit();
}

void ui_begin(Ui *ui, float output_height, float level)
{
    const float unit = SDL_clamp(roundf(output_height / 1080.0f / FONT_UNIT_STEP) * FONT_UNIT_STEP, 0.6f, 3.0f);

    ui->unit = unit;
    ui->level = level;
    if (fabsf(unit - ui->font_unit) > 0.01f && !open_fonts(ui, unit))
        SDL_Log("lumen: could not reopen fonts: %s", SDL_GetError());
}

float ui_px(const Ui *ui, float px_at_1080)
{
    return roundf(px_at_1080 * ui->unit);
}

static void set_color(Ui *ui, Rgb c)
{
    /* SDL scales by the SDR white point itself: 1.0 is SDR white. */
    SDL_SetRenderColorScale(ui->renderer, ui->level);
    SDL_SetRenderDrawColorFloat(ui->renderer, c.r, c.g, c.b, 1.0f);
}

void ui_rect(Ui *ui, SDL_FRect rect, Rgb color)
{
    set_color(ui, color);
    SDL_RenderFillRect(ui->renderer, &rect);
}

void ui_round_rect(Ui *ui, SDL_FRect rect, float radius, Rgb color)
{
    enum { POINTS = 4 * (CORNER_SEGMENTS + 1) };
    SDL_Vertex v[POINTS + 1];
    int idx[POINTS * 3];
    const SDL_FColor fc = { color.r, color.g, color.b, 1.0f };
    const float r = fminf(radius, fminf(rect.w, rect.h) / 2.0f);
    const float cx[4] = { rect.x + rect.w - r, rect.x + r, rect.x + r, rect.x + rect.w - r };
    const float cy[4] = { rect.y + r, rect.y + r, rect.y + rect.h - r, rect.y + rect.h - r };

    v[0] = (SDL_Vertex){ { rect.x + rect.w / 2, rect.y + rect.h / 2 }, fc, { 0, 0 } };
    for (int corner = 0, n = 1; corner < 4; corner++) {
        for (int s = 0; s <= CORNER_SEGMENTS; s++, n++) {
            /* corners in order top-right, top-left, bottom-left, bottom-right */
            const float a = ((float)corner + (float)s / CORNER_SEGMENTS) * PI_F / 2.0f;
            v[n] = (SDL_Vertex){ { cx[corner] + r * cosf(a), cy[corner] - r * sinf(a) }, fc, { 0, 0 } };
        }
    }
    for (int i = 0; i < POINTS; i++) {
        idx[i * 3] = 0;
        idx[i * 3 + 1] = 1 + i;
        idx[i * 3 + 2] = 1 + (i + 1) % POINTS;
    }
    SDL_SetRenderColorScale(ui->renderer, ui->level);
    SDL_RenderGeometry(ui->renderer, NULL, v, POINTS + 1, idx, POINTS * 3);
}

void ui_round_frame(Ui *ui, SDL_FRect rect, float radius, float width, Rgb border, Rgb fill)
{
    const SDL_FRect inner = { rect.x + width, rect.y + width, rect.w - 2 * width, rect.h - 2 * width };

    ui_round_rect(ui, rect, radius, border);
    ui_round_rect(ui, inner, fmaxf(radius - width, 0.0f), fill);
}

float ui_text_width(Ui *ui, FontRole role, const char *text)
{
    int w = 0, h = 0;

    if (!ui->fonts[role] || !TTF_GetStringSize(ui->fonts[role], text, 0, &w, &h))
        return 0.0f;
    return (float)w;
}

float ui_line_height(Ui *ui, FontRole role)
{
    return ui->fonts[role] ? (float)TTF_GetFontHeight(ui->fonts[role]) : 0.0f;
}

float ui_text(Ui *ui, FontRole role, float x, float y, Rgb color, const char *text)
{
    if (!ui->fonts[role] || !text || !text[0])
        return 0.0f;
    TTF_Text *t = TTF_CreateText(ui->engine, ui->fonts[role], text, 0);
    if (!t)
        return 0.0f;

    int w = 0, h = 0;
    TTF_GetTextSize(t, &w, &h);
    TTF_SetTextColorFloat(t, color.r, color.g, color.b, 1.0f);
    SDL_SetRenderColorScale(ui->renderer, ui->level);
    TTF_DrawRendererText(t, roundf(x), roundf(y));
    TTF_DestroyText(t);
    return (float)w;
}

float ui_text_wrapped(Ui *ui, FontRole role, float x, float y, float wrap_width, Rgb color, const char *text)
{
    if (!ui->fonts[role] || !text || !text[0])
        return 0.0f;
    TTF_Text *t = TTF_CreateText(ui->engine, ui->fonts[role], text, 0);
    if (!t)
        return 0.0f;

    int w = 0, h = 0;
    TTF_SetTextWrapWidth(t, (int)wrap_width);
    TTF_GetTextSize(t, &w, &h);
    TTF_SetTextColorFloat(t, color.r, color.g, color.b, 1.0f);
    SDL_SetRenderColorScale(ui->renderer, ui->level);
    TTF_DrawRendererText(t, roundf(x), roundf(y));
    TTF_DestroyText(t);
    return (float)h;
}

float ui_measure_wrapped(Ui *ui, FontRole role, float wrap_width, const char *text)
{
    int w = 0, h = 0;

    if (!ui->fonts[role] || !text || !text[0])
        return 0.0f;
    TTF_Text *t = TTF_CreateText(ui->engine, ui->fonts[role], text, 0);
    if (!t)
        return 0.0f;
    TTF_SetTextWrapWidth(t, (int)wrap_width);
    TTF_GetTextSize(t, &w, &h);
    TTF_DestroyText(t);
    return (float)h;
}

float ui_badge(Ui *ui, float x, float y, Rgb color, const char *text)
{
    const float pad_x = ui_px(ui, 12), pad_y = ui_px(ui, 5);
    const float w = ui_text_width(ui, FONT_LABEL, text) + 2 * pad_x;
    const float h = ui_line_height(ui, FONT_LABEL) + 2 * pad_y;
    const Rgb tint = { color.r * 0.18f, color.g * 0.18f, color.b * 0.18f };

    ui_round_rect(ui, (SDL_FRect){ x, y, w, h }, h / 2, tint);
    ui_text(ui, FONT_LABEL, x + pad_x, y + pad_y, color, text);
    return w;
}

float ui_key_hint(Ui *ui, float x, float y, const char *key, const char *label)
{
    const float pad_x = ui_px(ui, 8), pad_y = ui_px(ui, 3);
    const float key_w = fmaxf(ui_text_width(ui, FONT_KEY, key) + 2 * pad_x, ui_px(ui, 26));
    const float key_h = ui_line_height(ui, FONT_KEY) + 2 * pad_y;
    const float label_y = y + (key_h - ui_line_height(ui, FONT_SMALL)) / 2;
    const SDL_FRect cap = { x, y, key_w, key_h };

    ui_round_frame(ui, cap, ui_px(ui, 5), fmaxf(ui_px(ui, 1), 1.0f), UI_BORDER, UI_SURFACE_HI);
    ui_text(ui, FONT_KEY, x + (key_w - ui_text_width(ui, FONT_KEY, key)) / 2, y + pad_y, UI_TEXT, key);

    const float gap = ui_px(ui, 8);
    return key_w + gap + ui_text(ui, FONT_SMALL, x + key_w + gap, label_y, UI_TEXT_DIM, label);
}

void ui_slider(Ui *ui, SDL_FRect track, float position)
{
    const float p = SDL_clamp(position, 0.0f, 1.0f);
    const float knob = track.h * 2.6f;

    ui_round_rect(ui, track, track.h / 2, UI_BORDER);
    ui_round_rect(ui, (SDL_FRect){ track.x, track.y, fmaxf(track.w * p, track.h), track.h }, track.h / 2, UI_ACCENT);
    ui_round_rect(ui, (SDL_FRect){ track.x + track.w * p - knob / 2, track.y + track.h / 2 - knob / 2, knob, knob },
                  knob / 2, UI_TEXT);
}
