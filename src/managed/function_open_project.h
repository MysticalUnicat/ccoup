// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_name.h"
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
/* Set root_fd, project_name and project_path. Returns 0 and prints why if that
 * fails. */
static int open_project(const char *dir)
{
    char real[PATH_MAX];
    root_fd = open(dir, O_RDONLY | O_DIRECTORY);
    if (root_fd < 0 || !realpath(dir, real)) {
        perror(dir);
        return 0;
    }
    snprintf(project_name, sizeof project_name, "%s", strrchr(real, '/') + 1);
    snprintf(project_path, sizeof project_path, "/proc/self/fd/%d", root_fd);
    return 1;
}
