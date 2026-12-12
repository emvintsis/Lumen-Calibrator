#include "app.h"
#include "hyprland.h"
#include "output.h"

#include <stdio.h>
#include <string.h>

#define HDR_CALIBRATE_VERSION "0.1.0"
#define APP_ID                "hdr-calibrate"  /* Wayland app id = Hyprland class */

static void usage(void)
{
    puts("hdr-calibrate " HDR_CALIBRATE_VERSION "\n"
         "Interactive HDR calibration for Wayland compositors (Hyprland).\n\n"
         "Usage: hdr-calibrate [--windowed] [--help | --version]\n\n"
         "  --windowed  start in a window instead of fullscreen (F toggles)\n\n"
         "Opens fullscreen on the focused display and walks through four tests:\n"
         "peak luminance, full-frame luminance, black level and SDR white.\n"
         "The result is a monitor snippet (hyprland.conf and hyprland.lua).");
}

static void print_result(const App *app)
{
    char report[2048];
    const CalibValues v = app_values(app);

    output_render(&v, app->desc, app->connector, report, sizeof report);
    fputs(report, stdout);
}

int main(int argc, char **argv)
{
    bool fullscreen = true;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage();
            return 0;
        }
        if (!strcmp(argv[i], "--windowed")) {
            fullscreen = false;
            continue;
        }
        if (!strcmp(argv[i], "--version")) {
            puts(HDR_CALIBRATE_VERSION);
            return 0;
        }
        fprintf(stderr, "hdr-calibrate: unknown option '%s' (see --help)\n", argv[i]);
        return 2;
    }

    SDL_SetAppMetadata("hdr-calibrate", HDR_CALIBRATE_VERSION, APP_ID);
    if (hyprland_make_window_opaque(APP_ID) == HYPR_RULE_FAILED)
        fprintf(stderr, "hdr-calibrate: could not ask Hyprland to keep the window opaque; "
                        "make sure no opacity/blur/dim rule applies to class '" APP_ID "'\n");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "hdr-calibrate: SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    App app;
    if (!app_init(&app, fullscreen)) {
        fprintf(stderr, "hdr-calibrate: could not open an scRGB window: %s\n", SDL_GetError());
        app_destroy(&app);
        SDL_Quit();
        return 1;
    }

    while (!app.quit) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            app_handle_event(&app, &event);
        app_render(&app);
    }

    if (app.step == STEP_SUMMARY)
        print_result(&app);
    app_destroy(&app);
    SDL_Quit();
    return 0;
}
