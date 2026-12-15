// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_name.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
/* Set ccoup_root_fd, ccoup_project_name and ccoup_project_path. Returns 0 and prints
 * why if that fails. */
static int ccoup_open_project(const char *dir)
{
    char real[PATH_MAX];
    ccoup_root_fd = open(dir, O_RDONLY | O_DIRECTORY);
    if (ccoup_root_fd < 0 || !realpath(dir, real)) {
        perror(dir);
        return 0;
    }
    snprintf(ccoup_project_name, sizeof ccoup_project_name, "%s", strrchr(real, '/') + 1);
    snprintf(ccoup_project_path, sizeof ccoup_project_path, "/proc/self/fd/%d",
             ccoup_root_fd);
    return 1;
}
