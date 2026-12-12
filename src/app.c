#include "app.h"
#include "output.h"
#include "patterns.h"

#include <stdio.h>
#include <string.h>

#define TEXT_COLUMNS    112.0f  /* longest UI line must fit the width */
#define UI_TEXT_NITS    150.0f
#define DIM_TEXT_NITS   8.0f    /* during the black test: no blooming */
#define REPORT_LEN      2048

typedef struct {
    float sdr_white;
    float headroom;
    bool hdr;
} HdrState;

static HdrState hdr_state(const App *app)
{
    const SDL_PropertiesID p = SDL_GetRendererProperties(app->renderer);

    return (HdrState){
        .sdr_white = SDL_GetFloatProperty(p, SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT, 1.0f),
        .headroom = SDL_GetFloatProperty(p, SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT, 1.0f),
        .hdr = SDL_GetBooleanProperty(p, SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, false),
    };
}

static void update_display_name(App *app)
{
    const char *name = SDL_GetDisplayName(SDL_GetDisplayForWindow(app->window));

    calib_parse_display_name(name ? name : "Unknown display", app->desc, sizeof app->desc,
                             app->connector, sizeof app->connector);
}

/* A step's starting value depends on the display peak, which SDL only knows
 * once the window has been presented on an HDR output: initialise lazily. */
static void ensure_started(App *app, HdrState s)
{
    if (!s.hdr || app->step >= STEP_SUMMARY || app->started[app->step])
        return;
    app->values[app->step] = calib_range(app->step, calib_display_peak(s.sdr_white, s.headroom)).initial;
    app->started[app->step] = true;
}

static void enter_step(App *app, CalibStep step)
{
    app->step = step;
    app->status[0] = '\0';
}

bool app_init(App *app, bool fullscreen)
{
    memset(app, 0, sizeof *app);
    app->show_help = true;

    app->window = SDL_CreateWindow("hdr-calibrate", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!app->window)
        return false;

    const SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_RENDERER_CREATE_WINDOW_POINTER, app->window);
    /* scRGB: linear, values above 1.0 go into the HDR headroom */
    SDL_SetNumberProperty(props, SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER, SDL_COLORSPACE_SRGB_LINEAR);
    SDL_SetNumberProperty(props, SDL_PROP_RENDERER_CREATE_PRESENT_VSYNC_NUMBER, 1);
    app->renderer = SDL_CreateRendererWithProperties(props);
    SDL_DestroyProperties(props);
    if (!app->renderer)
        return false;

    SDL_SetWindowFullscreen(app->window, fullscreen);
    update_display_name(app);
    enter_step(app, STEP_PEAK);
    return true;
}

CalibValues app_values(const App *app)
{
    return (CalibValues){
        .peak = app->values[STEP_PEAK],
        .fullframe = app->values[STEP_FULLFRAME],
        .black = app->values[STEP_BLACK],
        .sdr_white = app->values[STEP_SDR_WHITE],
    };
}

static void adjust(App *app, int direction, bool fine)
{
    const HdrState s = hdr_state(app);

    if (app->step >= STEP_SUMMARY || !app->started[app->step])
        return;
    const CalibRange r = calib_range(app->step, calib_display_peak(s.sdr_white, s.headroom));
    app->values[app->step] = calib_step_value(app->values[app->step], direction, fine, r);
}

static void reset_step(App *app)
{
    if (app->step < STEP_SUMMARY)
        app->started[app->step] = false;
}

static void export_result(App *app, bool to_clipboard)
{
    char report[REPORT_LEN], path[4200];
    const CalibValues v = app_values(app);

    output_render(&v, app->desc, app->connector, report, sizeof report);
    if (to_clipboard) {
        snprintf(app->status, sizeof app->status, "%s",
                 output_copy(report) ? "Copied to clipboard." : "wl-copy failed (is wl-clipboard installed?)");
    } else if (output_save(report, app->connector, path, sizeof path)) {
        snprintf(app->status, sizeof app->status, "Saved to %.140s", path);
    } else {
        snprintf(app->status, sizeof app->status, "Could not save the result file.");
    }
}

static void handle_key(App *app, const SDL_KeyboardEvent *key)
{
    const bool fine = (key->mod & SDL_KMOD_SHIFT) != 0;

    switch (key->key) {
    case SDLK_UP: case SDLK_RIGHT: case SDLK_KP_PLUS: case SDLK_EQUALS:
        adjust(app, +1, fine); break;
    case SDLK_DOWN: case SDLK_LEFT: case SDLK_KP_MINUS: case SDLK_MINUS:
        adjust(app, -1, fine); break;
    case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE:
        if (app->step < STEP_SUMMARY)
            enter_step(app, app->step + 1);
        break;
    case SDLK_BACKSPACE:
        if (app->step > STEP_PEAK)
            enter_step(app, app->step - 1);
        break;
    case SDLK_R: reset_step(app); break;
    case SDLK_H: app->show_help = !app->show_help; break;
    case SDLK_F: case SDLK_F11:
        SDL_SetWindowFullscreen(app->window, !(SDL_GetWindowFlags(app->window) & SDL_WINDOW_FULLSCREEN));
        break;
    case SDLK_S: if (app->step == STEP_SUMMARY) export_result(app, false); break;
    case SDLK_C: if (app->step == STEP_SUMMARY) export_result(app, true); break;
    case SDLK_ESCAPE: case SDLK_Q: app->quit = true; break;
    default: break;
    }
}

void app_handle_event(App *app, const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_QUIT:
        app->quit = true;
        break;
    case SDL_EVENT_KEY_DOWN:
        handle_key(app, &event->key);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (event->wheel.y != 0.0f)
            adjust(app, event->wheel.y > 0 ? +1 : -1, (SDL_GetModState() & SDL_KMOD_SHIFT) != 0);
        break;
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
        update_display_name(app);
        break;
    default:
        break;
    }
}

static const char *step_hint(CalibStep step)
{
    switch (step) {
    case STEP_PEAK:
    case STEP_FULLFRAME:
        return "Lower the value until the checkerboard is visible, then raise it until it just disappears.";
    case STEP_BLACK:
        return "Dark room recommended. Lower the value until the checkerboard just disappears into black.";
    case STEP_SDR_WHITE:
        return "Pick the white you find comfortable for documents and web pages: this is SDR app white.";
    default:
        return "";
    }
}

static float text_scale(const Canvas *c)
{
    return SDL_clamp(c->width / (TEXT_COLUMNS * TEXT_CHAR_PX), 1.0f, 3.0f);
}

static void draw_help(const App *app, const Canvas *c)
{
    const float text_size = text_scale(c);
    const float line = TEXT_CHAR_PX * text_size * 1.6f;
    const float nits = app->step == STEP_BLACK ? DIM_TEXT_NITS : UI_TEXT_NITS;
    const float y0 = c->height - line * 4.5f;
    char buf[256];

    if (!app->show_help)
        return;
    if (app->step != STEP_BLACK && app->step != STEP_PEAK)
        pat_fill(c, (SDL_FRect){ 0, y0 - line * 0.5f, c->width, c->height - y0 + line * 0.5f }, 0.0f);

    snprintf(buf, sizeof buf, "%s   [%s on %s]", calib_step_title(app->step), app->desc, app->connector);
    pat_text(c, line, y0, text_size, nits, buf);
    pat_text(c, line, y0 + line, text_size, nits, step_hint(app->step));
    snprintf(buf, sizeof buf, "Value: %.4g nits", app->values[app->step]);
    pat_text(c, line, y0 + 2 * line, text_size, nits, buf);
    pat_text(c, line, y0 + 3 * line, text_size, nits,
             "Up/Down or wheel: adjust (Shift: fine)   Enter: next   Backspace: back   R: reset   H: hide   Esc: quit");
}

static void draw_summary(const App *app, const Canvas *c)
{
    const float text_size = text_scale(c);
    const float line = TEXT_CHAR_PX * text_size * 1.6f;
    char report[REPORT_LEN];
    const CalibValues v = app_values(app);
    float y = line * 2.0f;

    pat_fill(c, (SDL_FRect){ 0, 0, c->width, c->height }, 0.0f);
    output_render(&v, app->desc, app->connector, report, sizeof report);

    for (char *ln = strtok(report, "\n"); ln; ln = strtok(NULL, "\n")) {
        pat_text(c, line * 2.0f, y, text_size, UI_TEXT_NITS, ln);
        y += line;
    }
    y += line;
    pat_text(c, line * 2.0f, y, text_size, UI_TEXT_NITS,
             "S: save to file   C: copy to clipboard   Backspace: back   Esc: quit (prints the result)");
    if (app->status[0])
        pat_text(c, line * 2.0f, y + line * 1.5f, text_size, UI_TEXT_NITS, app->status);
}

static void draw_no_hdr(const App *app, const Canvas *c)
{
    const float text_size = text_scale(c);
    const float line = TEXT_CHAR_PX * text_size * 1.6f;
    char buf[256];

    pat_fill(c, (SDL_FRect){ 0, 0, c->width, c->height }, 0.0f);
    snprintf(buf, sizeof buf, "HDR is not active on %s (%s).", app->desc, app->connector);
    pat_text(c, line * 2, line * 2, text_size, 80.0f, buf);
    pat_text(c, line * 2, line * 3, text_size, 80.0f,
             "Enable it in your compositor (Hyprland: cm = hdr, bitdepth = 10) or move this window to an HDR display.");
    pat_text(c, line * 2, line * 4, text_size, 80.0f, "Esc: quit");
}

void app_render(App *app)
{
    const HdrState s = hdr_state(app);
    int w = 0, h = 0;

    SDL_GetCurrentRenderOutputSize(app->renderer, &w, &h);
    ensure_started(app, s);
    const Canvas c = { .renderer = app->renderer, .sdr_white = s.sdr_white, .width = (float)w, .height = (float)h };

    if (!s.hdr)
        draw_no_hdr(app, &c);
    else if (app->step == STEP_PEAK)
        pat_peak(&c, app->values[STEP_PEAK]);
    else if (app->step == STEP_FULLFRAME)
        pat_fullframe(&c, app->values[STEP_FULLFRAME]);
    else if (app->step == STEP_BLACK)
        pat_black(&c, app->values[STEP_BLACK]);
    else if (app->step == STEP_SDR_WHITE)
        pat_sdr_white(&c, app->values[STEP_SDR_WHITE]);

    if (s.hdr && app->step == STEP_SUMMARY)
        draw_summary(app, &c);
    else if (s.hdr)
        draw_help(app, &c);
    SDL_RenderPresent(app->renderer);
}

void app_destroy(App *app)
{
    if (app->renderer)
        SDL_DestroyRenderer(app->renderer);
    if (app->window)
        SDL_DestroyWindow(app->window);
}
