#ifndef HDR_CALIBRATE_APP_H
#define HDR_CALIBRATE_APP_H

#include "calib.h"

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    CalibStep step;
    float values[STEP_COUNT];
    bool started[STEP_COUNT];  /* a step's value is initialised on first visit */
    bool show_help;
    bool quit;
    char status[160];
    char desc[128];
    char connector[32];
} App;

bool app_init(App *app, bool fullscreen);
void app_handle_event(App *app, const SDL_Event *event);
void app_render(App *app);
/* Final values, printed to stdout when the user leaves the summary. */
CalibValues app_values(const App *app);
void app_destroy(App *app);

#endif
