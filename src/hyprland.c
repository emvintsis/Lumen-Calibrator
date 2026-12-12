#define _POSIX_C_SOURCE 200809L
#include "hyprland.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

#define REPLY_LEN 256
#define IPC_TIMEOUT_SEC 1  /* never hang the app on a stuck compositor */

static int connect_socket(void)
{
    const char *runtime = getenv("XDG_RUNTIME_DIR");
    const char *sig = getenv("HYPRLAND_INSTANCE_SIGNATURE");
    struct sockaddr_un addr = { .sun_family = AF_UNIX };

    if (!runtime || !sig || !sig[0])
        return -1;
    const int n = snprintf(addr.sun_path, sizeof addr.sun_path, "%s/hypr/%s/.socket.sock", runtime, sig);
    if (n < 0 || (size_t)n >= sizeof addr.sun_path)
        return -1;

    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return -1;
    const struct timeval timeout = { .tv_sec = IPC_TIMEOUT_SEC };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/* One request per connection, as hyprctl does. */
static bool request(int fd, const char *cmd, char *reply, size_t reply_len)
{
    const size_t len = strlen(cmd);
    size_t got = 0;
    ssize_t r;

    if (write(fd, cmd, len) != (ssize_t)len)
        return false;
    while (got + 1 < reply_len && (r = read(fd, reply + got, reply_len - 1 - got)) > 0)
        got += (size_t)r;
    reply[got] = '\0';
    return got > 0;
}

/* app_id is a compile-time constant of ours, but refuse anything that could
 * break out of the Lua string or the regex. */
static bool safe_app_id(const char *id)
{
    for (const char *p = id; *p; p++) {
        const char ch = *p;
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_'))
            return false;
    }
    return id[0] != '\0';
}

HyprResult hyprland_make_window_opaque(const char *app_id)
{
    char cmd[512], reply[REPLY_LEN];

    if (!getenv("HYPRLAND_INSTANCE_SIGNATURE"))
        return HYPR_NOT_RUNNING;
    if (!safe_app_id(app_id))
        return HYPR_RULE_FAILED;

    snprintf(cmd, sizeof cmd,
             "eval hl.window_rule({ match = { class = \"^(%s)$\" }, opacity = \"1.0 override\", "
             "opaque = true, no_blur = true, no_dim = true, no_shadow = true })",
             app_id);

    const int fd = connect_socket();
    if (fd < 0)
        return HYPR_RULE_FAILED;
    const bool ok = request(fd, cmd, reply, sizeof reply) && strncmp(reply, "ok", 2) == 0;
    close(fd);
    return ok ? HYPR_RULE_ADDED : HYPR_RULE_FAILED;
}
