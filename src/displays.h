/* Connected displays and their HDR support. */
#ifndef LUMEN_DISPLAYS_H
#define LUMEN_DISPLAYS_H

#include "edid.h"

#include <SDL3/SDL.h>

#define MAX_DISPLAYS 8

typedef struct {
    SDL_DisplayID id;
    char desc[128];
    char connector[32];
    int width;
    int height;
    float refresh;
    bool hdr_on;  /* what the compositor reports */
    EdidHdrInfo edid;
    HdrSupport support;
} DisplayInfo;

/* Fills out[] with up to max displays; returns the count. */
int displays_scan(DisplayInfo *out, int max);

/* "HDR10 · HLG · BT.2020 · 1156 nits peak" or a reason it has none. */
void displays_describe_edid(const DisplayInfo *d, char *buf, size_t len);

#endif
