#define _POSIX_C_SOURCE 200809L
#include "../src/fonts.h"
#include "../src/i18n.h"
#include "check.h"

#include <SDL3_ttf/SDL_ttf.h>
#include <stdlib.h>
#include <string.h>

/* The printf conversions of a string, e.g. "%s%d", so translations cannot
 * swap or drop arguments. */
static void conversions(const char *s, char *out, size_t len)
{
    size_t n = 0;

    for (; *s && n + 2 < len; s++) {
        if (s[0] == '%' && s[1]) {
            out[n++] = '%';
            out[n++] = s[1];
            s++;
        }
    }
    out[n] = '\0';
}

static void test_every_language_defines_every_string(void)
{
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        for (int s = 0; s < S_COUNT; s++) {
            const char *text = i18n_raw((Lang)lang, (Str)s);
            if (!text || !text[0])
                fprintf(stderr, "lang %d is missing string %d\n", lang, s);
            CHECK(text && text[0]);
        }
    }
}

static void test_format_specifiers_match_english(void)
{
    char en[16], other[16];

    for (int s = 0; s < S_COUNT; s++) {
        conversions(i18n_raw(LANG_EN, (Str)s), en, sizeof en);
        for (int lang = 1; lang < LANG_COUNT; lang++) {
            const char *text = i18n_raw((Lang)lang, (Str)s);
            conversions(text ? text : "", other, sizeof other);
            if (strcmp(en, other) != 0)
                fprintf(stderr, "lang %d string %d: '%s' vs English '%s'\n", lang, s, other, en);
            CHECK(strcmp(en, other) == 0);
        }
    }
}

static void test_language_codes(void)
{
    CHECK(i18n_from_code("fr_FR.UTF-8") == LANG_FR);
    CHECK(i18n_from_code("pt_BR") == LANG_PT);
    CHECK(i18n_from_code("es-MX") == LANG_ES);
    CHECK(i18n_from_code("ru") == LANG_RU);
    CHECK(i18n_from_code("zh_CN.UTF-8") == LANG_ZH);
    CHECK(i18n_from_code("de_DE.UTF-8") == LANG_EN);
    CHECK(i18n_from_code("fry") == LANG_EN);
    CHECK(i18n_from_code("C") == LANG_EN);
    CHECK(i18n_from_code(NULL) == LANG_EN);
}

static void test_detect_reads_locale_variables_in_order(void)
{
    setenv("LC_ALL", "", 1);
    setenv("LC_MESSAGES", "ru_RU.UTF-8", 1);
    setenv("LANG", "fr_FR.UTF-8", 1);
    CHECK(i18n_detect() == LANG_RU);
    setenv("LC_ALL", "zh_CN.UTF-8", 1);
    CHECK(i18n_detect() == LANG_ZH);
    unsetenv("LC_ALL");
    unsetenv("LC_MESSAGES");
    CHECK(i18n_detect() == LANG_FR);
    unsetenv("LANG");
    CHECK(i18n_detect() == LANG_EN);
}

static void test_tr_follows_current_language(void)
{
    i18n_set(LANG_FR);
    CHECK(strcmp(tr(S_KEY_QUIT), "Quitter") == 0);
    i18n_set((Lang)42);
    CHECK(i18n_get() == LANG_EN);
    CHECK(strcmp(tr(S_KEY_QUIT), "Quit") == 0);
    CHECK(i18n_raw(LANG_EN, S_COUNT) == NULL);
}

static TTF_Font *open_embedded(FontFace face)
{
    const FontData fd = font_data(face);
    return TTF_OpenFontIO(SDL_IOFromConstMem(fd.data, fd.size), true, 16.0f);
}

/* Every character of every translation must exist in Inter or in the
 * embedded Chinese subset: otherwise it would render as a box. */
static void test_glyph_coverage(void)
{
    if (!TTF_Init()) {
        CHECK(!"TTF_Init failed");
        return;
    }
    TTF_Font *faces[] = { open_embedded(FACE_REGULAR), open_embedded(FACE_SEMIBOLD) };
    TTF_Font *cjk[] = { open_embedded(FACE_CJK_REGULAR), open_embedded(FACE_CJK_BOLD) };

    for (int f = 0; f < 2; f++) {
        CHECK(faces[f] && cjk[f]);
        for (int lang = 0; lang < LANG_COUNT && faces[f] && cjk[f]; lang++) {
            for (int s = 0; s < S_COUNT; s++) {
                const char *p = i18n_raw((Lang)lang, (Str)s);
                size_t left = p ? strlen(p) : 0;
                while (left > 0) {
                    const Uint32 cp = SDL_StepUTF8(&p, &left);
                    const bool ok = cp < 0x20 || TTF_FontHasGlyph(faces[f], cp) || TTF_FontHasGlyph(cjk[f], cp);
                    if (!ok)
                        fprintf(stderr, "lang %d string %d: no glyph for U+%04X\n", lang, s, (unsigned)cp);
                    CHECK(ok);
                }
            }
        }
    }
    for (int f = 0; f < 2; f++) {
        if (faces[f])
            TTF_CloseFont(faces[f]);
        if (cjk[f])
            TTF_CloseFont(cjk[f]);
    }
    TTF_Quit();
}

void run_i18n_tests(void)
{
    test_every_language_defines_every_string();
    test_format_specifiers_match_english();
    test_language_codes();
    test_detect_reads_locale_variables_in_order();
    test_tr_follows_current_language();
    test_glyph_coverage();
}
