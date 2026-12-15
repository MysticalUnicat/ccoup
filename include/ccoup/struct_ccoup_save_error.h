// ccoup
#pragma once
#include <stdint.h>
/* What is wrong with the code in a managed file that was saved anyway. */
struct ccoup_save_error {
    char *path;
    char *text;     /* lines */
    uint64_t state; /* of the file when it was saved */
};
