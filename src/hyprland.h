/* Optional Hyprland integration over its IPC socket. */
#ifndef HDR_CALIBRATE_HYPRLAND_H
#define HDR_CALIBRATE_HYPRLAND_H

#include <stdbool.h>

typedef enum {
    HYPR_NOT_RUNNING,  /* not a Hyprland session: nothing to do   */
    HYPR_RULE_ADDED,
    HYPR_RULE_FAILED,  /* Hyprland found, but the request failed */
} HyprResult;

/* Adds a window rule so the window with this app id is never translucent,
 * blurred, dimmed or shadowed: any of those would falsify the test patterns.
 * Must be called before the window is mapped. Needs a Lua-configured
 * Hyprland (0.55+); the rule lasts until the next config reload. */
HyprResult hyprland_make_window_opaque(const char *app_id);

#endif
