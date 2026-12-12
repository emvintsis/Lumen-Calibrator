/* Exporting results: stdout, a file and the Wayland clipboard. */
#ifndef LUMEN_OUTPUT_H
#define LUMEN_OUTPUT_H

#include "calib.h"

#include <stdbool.h>
#include <stddef.h>

/* Both snippets with a short header, ready to paste. */
int output_render(const CalibValues *v, const char *desc, const char *connector, char *buf, size_t len);

/* Writes to $XDG_CONFIG_HOME/lumen/<connector>.txt.
 * On success, the path is copied to path_out. */
bool output_save(const char *text, const char *connector, char *path_out, size_t path_len);

/* True when the user's Hyprland is configured in Lua (hypr/hyprland.lua exists). */
bool output_prefers_lua(void);

/* Pipes the text to wl-copy. */
bool output_copy(const char *text);

#endif
