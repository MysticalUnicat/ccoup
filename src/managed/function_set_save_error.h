// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_n_save_errors.h"
#include "ccoup/global_save_errors.h"
#include "ccoup/struct_save_error.h"
#include "function_file_state.h"
/* Remember what is wrong with a file, or that nothing is if text is empty. */
static int set_save_error(const char *path, const char *text)
{
    size_t i = 0;
    while (i < n_save_errors && strcmp(save_errors[i].path, path) != 0)
        i++;
    if (i < n_save_errors) {
        free(save_errors[i].path);
        free(save_errors[i].text);
        save_errors[i] = save_errors[--n_save_errors];
    }
    if (!*text)
        return 0;
    struct save_error *v = realloc(save_errors, (n_save_errors + 1) * sizeof *v);
    if (!v)
        return -ENOMEM;
    save_errors = v;
    struct save_error e = {strdup(path), strdup(text), file_state(path)};
    if (!e.path || !e.text) {
        free(e.path);
        free(e.text);
        return -ENOMEM;
    }
    save_errors[n_save_errors++] = e;
    return 0;
}
