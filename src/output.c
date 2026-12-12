#define _POSIX_C_SOURCE 200809L
#include "output.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int output_render(const CalibValues *v, const char *desc, const char *connector, char *buf, size_t len)
{
    char hyprlang[512], lua[512];

    calib_format_hyprlang(v, desc, hyprlang, sizeof hyprlang);
    calib_format_lua(v, desc, lua, sizeof lua);
    return snprintf(buf, len,
                    "# lumen result for %s (%s)\n"
                    "# Merge these keys into your existing monitor rule.\n\n"
                    "# hyprland.conf\n%s\n"
                    "-- hyprland.lua\n%s",
                    desc, connector[0] ? connector : "unknown output", hyprlang, lua);
}

static bool make_dir(const char *path)
{
    return mkdir(path, 0755) == 0 || errno == EEXIST;
}

static bool config_dir(char *buf, size_t len)
{
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    int n;

    if (xdg && xdg[0])
        n = snprintf(buf, len, "%s", xdg);
    else if (home && home[0])
        n = snprintf(buf, len, "%s/.config", home);
    else
        return false;
    if (n < 0 || (size_t)n >= len || !make_dir(buf))
        return false;
    n = snprintf(buf + n, len - (size_t)n, "/lumen");
    return n > 0 && make_dir(buf);
}

/* Connector names are short and tame, but never let one escape the directory. */
static void safe_name(const char *in, char *out, size_t len)
{
    size_t i = 0;

    for (; in[i] && i + 1 < len; i++) {
        const char ch = in[i];
        const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                        (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        out[i] = ok ? ch : '_';
    }
    out[i] = '\0';
    if (i == 0)
        snprintf(out, len, "display");
}

bool output_save(const char *text, const char *connector, char *path_out, size_t path_len)
{
    char dir[4096], name[64];

    if (!config_dir(dir, sizeof dir))
        return false;
    safe_name(connector, name, sizeof name);

    const int n = snprintf(path_out, path_len, "%s/%s.txt", dir, name);
    if (n < 0 || (size_t)n >= path_len)
        return false;

    FILE *f = fopen(path_out, "w");
    if (!f)
        return false;
    const bool ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}

bool output_prefers_lua(void)
{
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    char path[4096];
    struct stat st;

    if (xdg && xdg[0])
        snprintf(path, sizeof path, "%s/hypr/hyprland.lua", xdg);
    else if (home && home[0])
        snprintf(path, sizeof path, "%s/.config/hypr/hyprland.lua", home);
    else
        return false;
    return stat(path, &st) == 0;
}

bool output_copy(const char *text)
{
    FILE *p = popen("wl-copy 2>/dev/null", "w");

    if (!p)
        return false;
    const bool ok = fputs(text, p) >= 0;
    return pclose(p) == 0 && ok;
}
