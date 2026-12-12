#ifndef LUMEN_APP_H
#define LUMEN_APP_H

#include "calib.h"
#include "displays.h"
#include "ui.h"

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef enum { VIEW_SELECT, VIEW_CALIBRATE } View;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Ui ui;
    bool fullscreen;

    View view;
    DisplayInfo displays[MAX_DISPLAYS];
    int display_count;
    int selected;
    Uint64 next_scan;

    SDL_DisplayID target;
    char desc[128];
    char connector[32];

    CalibStep step;
    float values[STEP_COUNT];
    bool started[STEP_COUNT];  /* a step's value is initialised on first visit */
    bool show_help;
    bool lua_format;           /* summary shows hyprland.lua rather than .conf */
    bool quit;

    char status[512];
    Uint64 status_until;
} App;

bool app_init(App *app, bool fullscreen);
void app_handle_event(App *app, SDL_Event *event);
void app_render(App *app);
/* Final values, printed to stdout when the user leaves the summary. */
CalibValues app_values(const App *app);
/* The peak the compositor advertises for the window's display, in nits. */
float app_display_peak(const App *app);
bool app_window_hdr(const App *app);
void app_set_status(App *app, const char *text);
void app_destroy(App *app);

#endif
