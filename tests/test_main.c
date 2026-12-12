#include "check.h"

int check_failures;

int main(void)
{
    run_calib_tests();
    run_edid_tests();
    run_i18n_tests();
    if (check_failures) {
        fprintf(stderr, "%d check(s) failed\n", check_failures);
        return 1;
    }
    puts("all tests passed");
    return 0;
}
