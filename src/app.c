#include "app.h"
#include "output.h"
#include "i18n.h"
#include "patterns.h"
#include "views.h"

#include <stdio.h>
#include <string.h>

#define STATUS_MS       3500
#define RESCAN_MS       1500  /* picks up HDR being switched on in the compositor */
#define UI_LEVEL        1.0f
#define UI_LEVEL_DIM    0.05f /* during the black test: no blooming */
#define REPORT_LEN      2048

void app_set_status(App *app, const char *text)
{
    snprintf(app->status, sizeof app->status, "%s", text);
    app->status_until = SDL_GetTicks() + STATUS_MS;
}

static float renderer_float(const App *app, const char *prop, float fallback)
{
    return SDL_GetFloatProperty(SDL_GetRendererProperties(app->renderer), prop, fallback);
}

bool app_window_hdr(const App *app)
{
    return SDL_GetBooleanProperty(SDL_GetRendererProperties(app->renderer), SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, false);
}

float app_display_peak(const App *app)
{
    return calib_display_peak(renderer_float(app, SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT, 1.0f),
                              renderer_float(app, SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT, 1.0f));
}

static void rescan(App *app)
{
    app->display_count = displays_scan(app->displays, MAX_DISPLAYS);
    if (app->selected >= app->display_count)
        app->selected = app->display_count ? app->display_count - 1 : 0;
    app->next_scan = SDL_GetTicks() + RESCAN_MS;
}

static int first_active_display(const App *app)
{
    for (int i = 0; i < app->display_count; i++) {
        if (app->displays[i].support == HDR_ACTIVE)
            return i;
    }
    return 0;
}

/* Starting values depend on the display peak, which SDL only knows once the
 * window has been presented on an HDR output: initialise lazily, but every
 * step at once, so skipping through steps never leaves a value at zero. */
static void ensure_started(App *app)
{
    if (app->view != VIEW_CALIBRATE || !app_window_hdr(app))
        return;
    const float peak = app_display_peak(app);
    for (int step = 0; step < STEP_SUMMARY; step++) {
        if (!app->started[step]) {
            app->values[step] = calib_range((CalibStep)step, peak).initial;
            app->started[step] = true;
        }
    }
}

static void move_to_display(App *app, SDL_DisplayID id)
{
    const int pos = (int)SDL_WINDOWPOS_CENTERED_DISPLAY(id);

    if (app->fullscreen)
        SDL_SetWindowFullscreen(app->window, false);
    SDL_SetWindowPosition(app->window, pos, pos);
    if (app->fullscreen) {
        SDL_SetWindowFullscreenMode(app->window, NULL);
        SDL_SetWindowFullscreen(app->window, true);
    }
    SDL_SyncWindow(app->window);
}

static void start_calibration(App *app)
{
    const DisplayInfo *d = &app->displays[app->selected];

    if (app->display_count == 0)
        return;
    if (d->support != HDR_ACTIVE) {
        app_set_status(app, tr(S_ST_NOT_ACTIVE));
        return;
    }
    snprintf(app->desc, sizeof app->desc, "%s", d->desc);
    snprintf(app->connector, sizeof app->connector, "%s", d->connector);
    if (app->target != d->id)
        memset(app->started, 0, sizeof app->started);
    app->target = d->id;
    app->view = VIEW_CALIBRATE;
    app->step = STEP_PEAK;
    app->status_until = 0;
    move_to_display(app, d->id);
}

static bool create_renderer(App *app)
{
    const SDL_PropertiesID props = SDL_CreateProperties();

    SDL_SetPointerProperty(props, SDL_PROP_RENDERER_CREATE_WINDOW_POINTER, app->window);
    /* scRGB: linear, values above 1.0 go into the HDR headroom */
    SDL_SetNumberProperty(props, SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER, SDL_COLORSPACE_SRGB_LINEAR);
    SDL_SetNumberProperty(props, SDL_PROP_RENDERER_CREATE_PRESENT_VSYNC_NUMBER, 1);
    app->renderer = SDL_CreateRendererWithProperties(props);
    SDL_DestroyProperties(props);
    return app->renderer != NULL;
}

bool app_init(App *app, bool fullscreen)
{
    memset(app, 0, sizeof *app);
    app->show_help = true;
    app->fullscreen = fullscreen;
    app->lua_format = output_prefers_lua();

    app->window = SDL_CreateWindow("Lumen", 1280, 800, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!app->window || !create_renderer(app) || !ui_init(&app->ui, app->renderer))
        return false;

    SDL_SetWindowMinimumSize(app->window, 960, 600);
    SDL_SetWindowFullscreen(app->window, fullscreen);
    rescan(app);
    app->selected = first_active_display(app);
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
    if (app->view != VIEW_CALIBRATE || app->step >= STEP_SUMMARY || !app->started[app->step])
        return;
    const CalibRange r = calib_range(app->step, app_display_peak(app));
    app->values[app->step] = calib_step_value(app->values[app->step], direction, fine, r);
}

static void export_result(App *app, bool to_clipboard)
{
    char text[REPORT_LEN], path[400], msg[440];
    const CalibValues v = app_values(app);

    if (to_clipboard) {
        if (app->lua_format)
            calib_format_lua(&v, app->desc, text, sizeof text);
        else
            calib_format_hyprlang(&v, app->desc, text, sizeof text);
        app_set_status(app, output_copy(text) ? tr(S_ST_COPIED) : tr(S_ST_COPY_FAIL));
        return;
    }
    output_render(&v, app->desc, app->connector, text, sizeof text);
    if (output_save(text, app->connector, path, sizeof path)) {
        snprintf(msg, sizeof msg, tr(S_ST_SAVED), path);
        app_set_status(app, msg);
    } else {
        app_set_status(app, tr(S_ST_SAVE_FAIL));
    }
}

static void select_key(App *app, SDL_Keycode key)
{
    switch (key) {
    case SDLK_UP: case SDLK_LEFT:
        if (app->selected > 0)
            app->selected--;
        break;
    case SDLK_DOWN: case SDLK_RIGHT: case SDLK_TAB:
        if (app->selected + 1 < app->display_count)
            app->selected++;
        break;
    case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE:
        start_calibration(app);
        break;
    case SDLK_L:
        i18n_set((Lang)((i18n_get() + 1) % LANG_COUNT));
        break;
    case SDLK_R:
        rescan(app);
        app_set_status(app, tr(S_ST_RESCANNED));
        break;
    default:
        break;
    }
}

static void calibrate_key(App *app, SDL_Keycode key, bool fine)
{
    switch (key) {
    case SDLK_UP: case SDLK_RIGHT: case SDLK_KP_PLUS: case SDLK_EQUALS:
        adjust(app, +1, fine); break;
    case SDLK_DOWN: case SDLK_LEFT: case SDLK_KP_MINUS: case SDLK_MINUS:
        adjust(app, -1, fine); break;
    case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE:
        if (app->step < STEP_SUMMARY)
            app->step++;
        break;
    case SDLK_BACKSPACE:
        if (app->step > STEP_PEAK && app_window_hdr(app))
            app->step--;
        else
            app->view = VIEW_SELECT;
        break;
    case SDLK_R:
        if (app->step < STEP_SUMMARY)
            app->started[app->step] = false;
        break;
    case SDLK_H: app->show_help = !app->show_help; break;
    case SDLK_TAB: if (app->step == STEP_SUMMARY) app->lua_format = !app->lua_format; break;
    case SDLK_S: if (app->step == STEP_SUMMARY) export_result(app, false); break;
    case SDLK_C: if (app->step == STEP_SUMMARY) export_result(app, true); break;
    default: break;
    }
}

static bool is_adjust_key(SDL_Keycode k)
{
    return k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT ||
           k == SDLK_KP_PLUS || k == SDLK_KP_MINUS || k == SDLK_EQUALS || k == SDLK_MINUS;
}

static void handle_key(App *app, const SDL_KeyboardEvent *key)
{
    /* Auto-repeat only adjusts values: a held Enter must not skip steps. */
    if (key->repeat && !(app->view == VIEW_CALIBRATE && is_adjust_key(key->key)))
        return;
    if (key->key == SDLK_ESCAPE || key->key == SDLK_Q) {
        app->quit = true;
    } else if (key->key == SDLK_F || key->key == SDLK_F11) {
        app->fullscreen = !app->fullscreen;
        SDL_SetWindowFullscreen(app->window, app->fullscreen);
    } else if (app->view == VIEW_SELECT) {
        select_key(app, key->key);
    } else {
        calibrate_key(app, key->key, (key->mod & SDL_KMOD_SHIFT) != 0);
    }
}

/* A click on a display card picks it and starts; hovering changes nothing,
 * so the keyboard selection is never stolen by a resting pointer. */
static void handle_click(App *app, SDL_Event *event)
{
    if (app->view != VIEW_SELECT || event->button.button != SDL_BUTTON_LEFT)
        return;
    SDL_ConvertEventToRenderCoordinates(app->renderer, event);

    const int hit = view_select_hit(app, event->button.x, event->button.y);
    if (hit < 0)
        return;
    app->selected = hit;
    start_calibration(app);
}

void app_handle_event(App *app, SDL_Event *event)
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
    case SDL_EVENT_MOUSE_BUTTON_UP:
        handle_click(app, event);
        break;
    case SDL_EVENT_DISPLAY_ADDED:
    case SDL_EVENT_DISPLAY_REMOVED:
    case SDL_EVENT_WINDOW_HDR_STATE_CHANGED:
        rescan(app);
        break;
    default:
        break;
    }
}

static void render_calibration(App *app, const Canvas *c)
{
    switch (app->step) {
    case STEP_PEAK: pat_peak(c, app->values[STEP_PEAK]); break;
    case STEP_FULLFRAME: pat_fullframe(c, app->values[STEP_FULLFRAME]); break;
    case STEP_BLACK: pat_black(c, app->values[STEP_BLACK]); break;
    case STEP_SDR_WHITE: pat_sdr_white(c, app->values[STEP_SDR_WHITE]); break;
    default: break;
    }
    if (app->step == STEP_SUMMARY)
        view_summary(app, c);
    else if (app->show_help)
        view_step_panel(app, c);
}

void app_render(App *app)
{
    int w = 0, h = 0;

    if (app->view == VIEW_SELECT && SDL_GetTicks() >= app->next_scan)
        rescan(app);
    ensure_started(app);
    SDL_GetCurrentRenderOutputSize(app->renderer, &w, &h);

    const Canvas c = {
        .renderer = app->renderer,
        .sdr_white = renderer_float(app, SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT, 1.0f),
        .width = (float)w,
        .height = (float)h,
    };
    const bool dim = app->view == VIEW_CALIBRATE && app->step == STEP_BLACK;

    ui_begin(&app->ui, c.height, dim ? UI_LEVEL_DIM : UI_LEVEL);
    if (app->view == VIEW_SELECT)
        view_select(app, &c);
    else if (!app_window_hdr(app))
        view_no_hdr(app, &c);
    else
        render_calibration(app, &c);
    SDL_RenderPresent(app->renderer);
}

void app_destroy(App *app)
{
    if (app->ui.engine)
        ui_destroy(&app->ui);
    if (app->renderer)
        SDL_DestroyRenderer(app->renderer);
    if (app->window)
        SDL_DestroyWindow(app->window);
}
