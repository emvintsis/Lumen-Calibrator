#include "patterns.h"
#include "calib.h"

#include <math.h>

#define WINDOW_AREA_FRACTION 0.10f  /* peak test window, as in VESA DisplayHDR */
#define CHECKER_CELLS        5
#define CHECKER_FRACTION     0.6f   /* checkerboard size relative to its box */

void pat_fill(const Canvas *c, SDL_FRect rect, float nits)
{
    SDL_SetRenderColorScale(c->renderer, calib_color_scale(nits, c->sdr_white));
    SDL_SetRenderDrawColorFloat(c->renderer, 1.0f, 1.0f, 1.0f, 1.0f);
    SDL_RenderFillRect(c->renderer, &rect);
}

void pat_text(const Canvas *c, float x, float y, float scale, float nits, const char *text)
{
    SDL_SetRenderColorScale(c->renderer, calib_color_scale(nits, c->sdr_white));
    SDL_SetRenderDrawColorFloat(c->renderer, 1.0f, 1.0f, 1.0f, 1.0f);
    SDL_SetRenderScale(c->renderer, scale, scale);
    SDL_RenderDebugText(c->renderer, x / scale, y / scale, text);
    SDL_SetRenderScale(c->renderer, 1.0f, 1.0f);
}

static SDL_FRect centered_square(const Canvas *c, float side)
{
    return (SDL_FRect){ (c->width - side) / 2.0f, (c->height - side) / 2.0f, side, side };
}

/* Checkerboard: cells alternate between test_nits and the surround, so it
 * vanishes exactly when the display can no longer tell them apart. */
static void checkerboard(const Canvas *c, SDL_FRect box, float test_nits)
{
    const float cell = box.w / CHECKER_CELLS;

    for (int row = 0; row < CHECKER_CELLS; row++) {
        for (int col = 0; col < CHECKER_CELLS; col++) {
            if ((row + col) % 2)
                continue;
            pat_fill(c, (SDL_FRect){ box.x + col * cell, box.y + row * cell, cell, cell }, test_nits);
        }
    }
}

static void clear_black(const Canvas *c)
{
    pat_fill(c, (SDL_FRect){ 0, 0, c->width, c->height }, 0.0f);
}

void pat_peak(const Canvas *c, float test_nits)
{
    const float side = sqrtf(WINDOW_AREA_FRACTION * c->width * c->height);
    const SDL_FRect box = centered_square(c, side);

    clear_black(c);
    pat_fill(c, box, PQ_MAX_NITS);
    checkerboard(c, centered_square(c, side * CHECKER_FRACTION), test_nits);
}

void pat_fullframe(const Canvas *c, float test_nits)
{
    const float side = fminf(c->width, c->height) * 0.5f;

    pat_fill(c, (SDL_FRect){ 0, 0, c->width, c->height }, PQ_MAX_NITS);
    checkerboard(c, centered_square(c, side), test_nits);
}

void pat_black(const Canvas *c, float test_nits)
{
    const float side = fminf(c->width, c->height) * 0.5f;

    clear_black(c);
    checkerboard(c, centered_square(c, side), test_nits);
}

/* sRGB grey (0..1) on a page whose white is white_nits, as Hyprland maps SDR. */
static float sdr_grey(float srgb, float white_nits)
{
    const float linear = srgb <= 0.04045f ? srgb / 12.92f : powf((srgb + 0.055f) / 1.055f, 2.4f);
    return linear * white_nits;
}

void pat_sdr_white(const Canvas *c, float white_nits)
{
    const float margin = c->width * 0.12f;
    const SDL_FRect page = { margin, c->height * 0.08f, c->width - 2 * margin, c->height * 0.72f };
    const float line_h = page.h / 22.0f;

    pat_fill(c, (SDL_FRect){ 0, 0, c->width, c->height }, sdr_grey(0.12f, white_nits));
    pat_fill(c, page, white_nits);
    pat_fill(c, (SDL_FRect){ page.x, page.y, page.w, line_h * 1.6f }, sdr_grey(0.25f, white_nits));

    for (int i = 0; i < 14; i++) {
        const float len = page.w * (0.55f + 0.35f * (float)((i * 7) % 5) / 4.0f);
        const SDL_FRect bar = { page.x + line_h, page.y + line_h * (3.5f + i * 1.2f), len - 2 * line_h, line_h * 0.45f };
        pat_fill(c, bar, sdr_grey(0.2f, white_nits));
    }
    for (int i = 0; i < 8; i++) {
        const float w = page.w / 8.0f;
        const SDL_FRect sw = { page.x + i * w, page.y + page.h - line_h * 2.5f, w, line_h * 2.5f };
        pat_fill(c, sw, sdr_grey((float)i / 7.0f, white_nits));
    }
}
