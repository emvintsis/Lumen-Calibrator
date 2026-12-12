/* Interface translations. Every language table must define every string:
 * tests/test_i18n.c checks that, the printf specifiers, and glyph coverage. */
#ifndef LUMEN_I18N_H
#define LUMEN_I18N_H

typedef enum { LANG_EN, LANG_FR, LANG_ES, LANG_PT, LANG_RU, LANG_ZH, LANG_COUNT } Lang;

typedef enum {
    S_LANG_NAME,  /* the language's own name */
    S_TAGLINE,
    S_SELECT_TITLE,
    S_SELECT_SUBTITLE,
    S_NO_DISPLAY,
    S_BADGE_ON,
    S_BADGE_OFF,
    S_BADGE_SDR,
    S_BADGE_UNKNOWN,
    S_ADV_READY_T,
    S_ADV_READY_B,
    S_ADV_OFF_T,
    S_ADV_OFF_B,
    S_ADV_SDR_T,
    S_ADV_SDR_B,
    S_ADV_UNK_T,
    S_ADV_UNK_B,
    S_EDID_NONE,
    S_EDID_NO_HDR,
    S_EDID_PEAK,        /* %s: luminance */
    S_KEY_CHOOSE,
    S_KEY_CALIBRATE,
    S_KEY_RESCAN,
    S_KEY_FULLSCREEN,
    S_KEY_QUIT,
    S_KEY_LANGUAGE,
    S_KEY_ADJUST,
    S_KEY_FINE,
    S_KEY_NEXT,
    S_KEY_BACK,
    S_KEY_RESET,
    S_KEY_HIDE,
    S_KEY_SAVE,
    S_KEY_COPY,
    S_KEY_FORMAT,
    S_KEY_CHOOSE_DISPLAY,
    S_STEP_PEAK,
    S_STEP_FULL,
    S_STEP_BLACK,
    S_STEP_SDR,
    S_INSTR_PEAK,
    S_INSTR_FULL,
    S_INSTR_BLACK,
    S_INSTR_SDR,
    S_STEP_OF,          /* %d: step, %d: total */
    S_NITS,
    S_DONE_LABEL,
    S_DONE_TITLE,
    S_DONE_MERGE,
    S_TILE_PEAK,
    S_TILE_FULL,
    S_TILE_BLACK,
    S_TILE_SDR,
    S_WAIT_BADGE,
    S_WAIT_TITLE,       /* %s: display */
    S_WAIT_BODY,
    S_THIS_DISPLAY,
    S_ST_NOT_ACTIVE,
    S_ST_RESCANNED,
    S_ST_COPIED,
    S_ST_COPY_FAIL,
    S_ST_SAVED,         /* %s: path */
    S_ST_SAVE_FAIL,
    S_COUNT
} Str;

/* Current language; English until set. */
void i18n_set(Lang lang);
Lang i18n_get(void);
const char *tr(Str s);

/* A specific language's string (may be NULL if a table is incomplete). */
const char *i18n_raw(Lang lang, Str s);

/* "fr_FR.UTF-8" -> LANG_FR, "zh_CN" -> LANG_ZH, "pt" -> LANG_PT. Unknown -> LANG_EN. */
Lang i18n_from_code(const char *code);
/* From LC_ALL, LC_MESSAGES, then LANG. */
Lang i18n_detect(void);

#endif
