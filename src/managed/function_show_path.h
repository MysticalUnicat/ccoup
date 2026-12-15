// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_system_dirs.h"
#include "function_skip_dir.h"
/* Write path relative to the project, or as <path> for a system header. */
static void show_path(char *out, size_t size, const char *project, const char *path)
{
    char real[PATH_MAX];
    const char *p = realpath(path, real) ? real : path, *rest = skip_dir(p, project);
    if (rest) {
        snprintf(out, size, "%s", rest);
        return;
    }
    for (const char *const *dir = system_dirs; *dir; dir++)
        if ((rest = skip_dir(p, *dir))) {
            snprintf(out, size, "<%s>", rest);
            return;
        }
    snprintf(out, size, *p == '/' || *p == '<' ? "%s" : "<%s>", p); /* else built into MIR */
}
