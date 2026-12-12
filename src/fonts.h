#ifndef LUMEN_FONTS_H
#define LUMEN_FONTS_H

#include <stddef.h>

/* The CJK faces are fallbacks for the others: Inter has no Chinese glyphs. */
typedef enum { FACE_REGULAR, FACE_SEMIBOLD, FACE_MONO, FACE_CJK_REGULAR, FACE_CJK_BOLD } FontFace;

typedef struct {
    const unsigned char *data;
    size_t size;
} FontData;

FontData font_data(FontFace face);

#endif
