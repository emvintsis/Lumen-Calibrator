/* Fonts compiled into the binary (C23 #embed), so the tool is one file.
 * Inter, JetBrains Mono and Noto Sans CJK (a subset, see tools/subset-cjk.py)
 * are under the SIL Open Font License 1.1, see assets/fonts/. */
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

static const unsigned char noto_sc_regular[] = {
#embed "../assets/fonts/NotoSansSC-Regular-subset.otf"
};

static const unsigned char noto_sc_bold[] = {
#embed "../assets/fonts/NotoSansSC-Bold-subset.otf"
};

FontData font_data(FontFace face)
{
    switch (face) {
    case FACE_SEMIBOLD:
        return (FontData){ inter_semibold, sizeof inter_semibold };
    case FACE_MONO:
        return (FontData){ jetbrains_mono, sizeof jetbrains_mono };
    case FACE_CJK_REGULAR:
        return (FontData){ noto_sc_regular, sizeof noto_sc_regular };
    case FACE_CJK_BOLD:
        return (FontData){ noto_sc_bold, sizeof noto_sc_bold };
    case FACE_REGULAR:
    default:
        return (FontData){ inter_regular, sizeof inter_regular };
    }
}
