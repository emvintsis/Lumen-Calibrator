#ifndef LUMEN_FONTS_H
#define LUMEN_FONTS_H

#include <stddef.h>

typedef enum { FACE_REGULAR, FACE_SEMIBOLD, FACE_MONO } FontFace;

typedef struct {
    const unsigned char *data;
    size_t size;
} FontData;

FontData font_data(FontFace face);

#endif
