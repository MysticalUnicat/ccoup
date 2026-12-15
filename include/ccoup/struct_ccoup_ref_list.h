// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
/* Lines of output of "ccoup deps". */
struct ccoup_ref_list {
    char project[PATH_MAX], file[PATH_MAX]; /* as given by realpath */
    char **v;
    size_t n, cap;
    int rc;
};
