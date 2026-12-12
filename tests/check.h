#ifndef LUMEN_CHECK_H
#define LUMEN_CHECK_H

#include <stdio.h>

extern int check_failures;

#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "%s:%d: FAIL %s\n", __FILE__, __LINE__, #cond); \
            check_failures++;                                               \
        }                                                                   \
    } while (0)

void run_calib_tests(void);
void run_edid_tests(void);
void run_i18n_tests(void);

#endif
