/* Fonts compiled into the binary (C23 #embed), so the tool is one file.
 * Inter and JetBrains Mono are under the SIL Open Font License 1.1,
 * see assets/fonts/. */
#include "fonts.h"

static const unsigned char inter_regular[] = {
#embed "../assets/fonts/Inter-Regular.ttf"
};

static const unsigned char inter_semibold[] = {
#embed "../assets/fonts/Inter-SemiBold.ttf"
};

static const unsigned char jetbrains_mono[] = {
#embed "../assets/fonts/JetBrainsMono-Regular.ttf"
};

FontData font_data(FontFace face)
{
    switch (face) {
    case FACE_SEMIBOLD:
        return (FontData){ inter_semibold, sizeof inter_semibold };
    case FACE_MONO:
        return (FontData){ jetbrains_mono, sizeof jetbrains_mono };
    case FACE_REGULAR:
    default:
        return (FontData){ inter_regular, sizeof inter_regular };
    }
}
