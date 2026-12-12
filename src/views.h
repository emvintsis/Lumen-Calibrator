/* Screens of the app, drawn over (or instead of) the test patterns. */
#ifndef LUMEN_VIEWS_H
#define LUMEN_VIEWS_H

#include "app.h"
#include "i18n.h"
#include "patterns.h"

typedef struct {
    const char *key;
    Str label;
} KeyHint;

/* Display picker with HDR compatibility of each display. */
void view_select(App *app, const Canvas *c);
/* Index of the display card at render coordinates (x, y), or -1. */
int view_select_hit(App *app, float x, float y);

/* Instructions, value and slider panel over a test pattern. */
void view_step_panel(App *app, const Canvas *c);
void view_summary(App *app, const Canvas *c);
/* The calibrated display left HDR mode. */
void view_no_hdr(App *app, const Canvas *c);

/* Shared pieces */
/* Hints are listed by importance: the row keeps as many as fit in max_width.
 * centered: x is the row's center instead of its left edge. */
void view_key_row(App *app, float x, float y, float max_width, bool centered, const KeyHint *hints, int count);
void view_status(App *app, const Canvas *c, float y);

#endif
