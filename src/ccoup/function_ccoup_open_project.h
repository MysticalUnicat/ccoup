// ccoup
#pragma once
#include <fcntl.h>
#include <stdio.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
/* Set ccoup_root_fd and ccoup_project_path. Returns 0 and prints why if that fails. */
static int ccoup_open_project(const char *dir)
{
    ccoup_root_fd = open(dir, O_RDONLY | O_DIRECTORY);
    if (ccoup_root_fd < 0) {
        perror(dir);
        return 0;
    }
    snprintf(ccoup_project_path, sizeof ccoup_project_path, "/proc/self/fd/%d",
             ccoup_root_fd);
    return 1;
}
