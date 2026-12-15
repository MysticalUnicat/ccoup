// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_name.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_printf.h"
/* The directory under include/ for a new header. */
static int ccoup_header_dir(char *out, size_t size, struct ccoup_buf *reason)
{
    char found[NAME_MAX + 1] = "";
    int n = 0, fd = openat(ccoup_root_fd, "include", O_RDONLY | O_DIRECTORY);
    DIR *d = fd < 0 ? NULL : fdopendir(fd);
    struct dirent *e;
    while (d && (e = readdir(d))) {
        struct stat st;
        if (e->d_name[0] == '.' || fstatat(fd, e->d_name, &st, 0) != 0 ||
            !S_ISDIR(st.st_mode))
            continue;
        if (n++ == 0 || strcmp(e->d_name, ccoup_project_name) == 0)
            snprintf(found, sizeof found, "%s", e->d_name);
    }
    if (d)
        closedir(d);
    else if (fd >= 0)
        close(fd);
    if (n > 1 && strcmp(found, ccoup_project_name) != 0) {
        ccoup_buf_printf(reason,
                         "include/ has more than one directory and none is called "
                         "%s, so there is no telling where new headers go\n",
                         ccoup_project_name);
        return -EINVAL;
    }
    snprintf(out, size, "include/%s", n ? found : ccoup_project_name);
    return 0;
}
