/* Drawing primitives for the interface: text, rounded shapes, key caps.
 * Colors are sRGB and relative to the SDR white of the display, scaled by
 * Ui.level so the interface can be dimmed during the black-level test. */
#ifndef LUMEN_UI_H
#define LUMEN_UI_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef struct {
    float r, g, b;
} Rgb;

typedef enum {
    FONT_TITLE,
    FONT_HEADING,
    FONT_BODY,
    FONT_SMALL,
    FONT_LABEL,
    FONT_VALUE,
    FONT_MONO,
    FONT_KEY,
    FONT_COUNT
} FontRole;

typedef struct {
    SDL_Renderer *renderer;
    TTF_TextEngine *engine;
    TTF_Font *fonts[FONT_COUNT];
    TTF_Font *fallbacks[FONT_COUNT];  /* CJK glyphs for each role */
    float font_unit;  /* unit the fonts were opened at */
    float unit;       /* 1.0 at 1080 px of output height */
    float level;      /* interface brightness, 1.0 = SDR white */
} Ui;

/* Palette, tuned for a near-black background. */
extern const Rgb UI_TEXT, UI_TEXT_DIM, UI_TEXT_FAINT, UI_ACCENT, UI_SURFACE,
    UI_SURFACE_HI, UI_BORDER, UI_GOOD, UI_WARN, UI_BAD;

bool ui_init(Ui *ui, SDL_Renderer *renderer);
void ui_destroy(Ui *ui);

/* Call once per frame with the output height: reopens fonts on resolution change. */
void ui_begin(Ui *ui, float output_height, float level);

float ui_px(const Ui *ui, float px_at_1080);

void ui_rect(Ui *ui, SDL_FRect rect, Rgb color);
void ui_round_rect(Ui *ui, SDL_FRect rect, float radius, Rgb color);
/* Outline of the given width, drawn inside rect over `fill`. */
void ui_round_frame(Ui *ui, SDL_FRect rect, float radius, float width, Rgb border, Rgb fill);

float ui_text_width(Ui *ui, FontRole role, const char *text);
float ui_line_height(Ui *ui, FontRole role);
/* Draws text with its top-left at (x, y); returns its width. */
float ui_text(Ui *ui, FontRole role, float x, float y, Rgb color, const char *text);

/* Wraps at wrap_width; returns the height used. */
float ui_text_wrapped(Ui *ui, FontRole role, float x, float y, float wrap_width, Rgb color, const char *text);

/* Height the wrapped text would take, without drawing it. */
float ui_measure_wrapped(Ui *ui, FontRole role, float wrap_width, const char *text);

/* A pill with text, e.g. a status badge; returns its width. */
float ui_badge(Ui *ui, float x, float y, Rgb color, const char *text);
/* A key cap followed by a label: [Enter] Next. Returns the total width. */
float ui_key_hint(Ui *ui, float x, float y, const char *key, const char *label);
/* Horizontal slider showing position 0..1. */
void ui_slider(Ui *ui, SDL_FRect track, float position);

#endif
