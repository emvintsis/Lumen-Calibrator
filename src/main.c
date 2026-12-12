#include "app.h"
#include "hyprland.h"
#include "i18n.h"
#include "output.h"

#include <stdio.h>
#include <string.h>

#define LUMEN_VERSION "0.2.0"
#define APP_ID                "lumen"  /* Wayland app id = Hyprland class */

static void usage(void)
{
    puts("lumen " LUMEN_VERSION "\n"
         "Interactive HDR calibration for Wayland compositors (Hyprland).\n\n"
         "Usage: lumen [--windowed] [--lang CODE] [--help | --version]\n\n"
         "  --windowed   start in a window instead of fullscreen (F toggles)\n"
         "  --lang CODE  interface language: en, fr, es, pt, ru, zh\n"
         "               (default: from LANG; press L to switch)\n\n"
         "Lists your displays with their HDR support, then walks the chosen one\n"
         "through four tests: peak luminance, full-screen luminance, black level\n"
         "and SDR white. The result is a monitor snippet for hyprland.lua or\n"
         "hyprland.conf.");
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

    i18n_set(i18n_detect());

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage();
            return 0;
        }
        if (!strcmp(argv[i], "--windowed")) {
            fullscreen = false;
            continue;
        }
        if (!strcmp(argv[i], "--lang") && i + 1 < argc) {
            i18n_set(i18n_from_code(argv[++i]));
            continue;
        }
        if (!strcmp(argv[i], "--version")) {
            puts(LUMEN_VERSION);
            return 0;
        }
        fprintf(stderr, "lumen: unknown option '%s' (see --help)\n", argv[i]);
        return 2;
    }

    SDL_SetAppMetadata("lumen", LUMEN_VERSION, APP_ID);
    if (hyprland_make_window_opaque(APP_ID) == HYPR_RULE_FAILED)
        fprintf(stderr, "lumen: could not ask Hyprland to keep the window opaque; "
                        "make sure no opacity/blur/dim rule applies to class '" APP_ID "'\n");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "lumen: SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    App app;
    if (!app_init(&app, fullscreen)) {
        fprintf(stderr, "lumen: could not open an scRGB window: %s\n", SDL_GetError());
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
