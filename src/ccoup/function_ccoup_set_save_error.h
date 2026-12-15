// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_n_save_errors.h"
#include "ccoup/global_ccoup_save_errors.h"
#include "ccoup/struct_ccoup_save_error.h"
#include "function_ccoup_file_state.h"
/* Remember what is wrong with a file, or that nothing is if text is empty. */
static int ccoup_set_save_error(const char *path, const char *text)
{
    size_t i = 0;
    while (i < ccoup_n_save_errors && strcmp(ccoup_save_errors[i].path, path) != 0)
        i++;
    if (i < ccoup_n_save_errors) {
        free(ccoup_save_errors[i].path);
        free(ccoup_save_errors[i].text);
        ccoup_save_errors[i] = ccoup_save_errors[--ccoup_n_save_errors];
    }
    if (!*text)
        return 0;
    struct ccoup_save_error *v =
        realloc(ccoup_save_errors, (ccoup_n_save_errors + 1) * sizeof *v);
    if (!v)
        return -ENOMEM;
    ccoup_save_errors = v;
    struct ccoup_save_error e = {strdup(path), strdup(text), ccoup_file_state(path)};
    if (!e.path || !e.text) {
        free(e.path);
        free(e.text);
        return -ENOMEM;
    }
    ccoup_save_errors[ccoup_n_save_errors++] = e;
    return 0;
}
