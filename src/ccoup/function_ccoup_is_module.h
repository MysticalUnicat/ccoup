// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <sys/stat.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_module_name.h"
static int ccoup_is_module(const char *name)
{
    char path[NAME_MAX + 16];
    if (!ccoup_is_module_name(name))
        return 0;
    for (int i = 0; i < 2; i++) {
        struct stat st;
        snprintf(path, sizeof path, "%s/%.255s", i ? "include" : "src", name);
        if (fstatat(ccoup_root_fd, path, &st, 0) == 0 && S_ISDIR(st.st_mode))
            return 1;
    }
    return 0;
}
