/* Test patterns, all expressed in absolute luminance (cd/m2 = nits). */
#ifndef HDR_CALIBRATE_PATTERNS_H
#define HDR_CALIBRATE_PATTERNS_H

#include <SDL3/SDL.h>

typedef struct {
    SDL_Renderer *renderer;
    float sdr_white;  /* SDR white point in scRGB units, from the renderer */
    float width;
    float height;
} Canvas;

#define TEXT_CHAR_PX 8.0f  /* SDL_RenderDebugText glyph size before scaling */

void pat_fill(const Canvas *c, SDL_FRect rect, float nits);
void pat_text(const Canvas *c, float x, float y, float scale, float nits, const char *text);

/* Black screen, 10% window at the signal maximum, checkerboard at test_nits. */
void pat_peak(const Canvas *c, float test_nits);
/* Whole screen at the signal maximum, checkerboard at test_nits. */
void pat_fullframe(const Canvas *c, float test_nits);
/* Black screen, checkerboard at test_nits. */
void pat_black(const Canvas *c, float test_nits);
/* A mock document page whose white is white_nits. */
void pat_sdr_white(const Canvas *c, float white_nits);

#endif
