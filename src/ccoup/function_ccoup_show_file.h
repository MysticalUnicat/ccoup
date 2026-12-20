// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_path.h"
#include "function_ccoup_show_path.h"
/* Show the path of a file that was read: relative to the project if it is in that. The
 * project is known by a directory that was opened, as its path can be hidden by the mount. */
static void ccoup_show_file(char out[PATH_MAX], const char *path) {
  char link[64], real[PATH_MAX], root[PATH_MAX];
  int fd = open(path, O_PATH | O_CLOEXEC);
  snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
  ssize_t n = fd < 0 ? -1 : readlink(link, real, sizeof real - 1);
  ssize_t n_root = readlink(ccoup_project_path, root, sizeof root - 1);
  if (fd >= 0) {
    close(fd);
  }
  if (n < 0 || n_root < 0) {
    ccoup_show_path(out, PATH_MAX, ccoup_project_path, path);
    return;
  }
  real[n] = root[n_root] = '\0';
  ccoup_show_path(out, PATH_MAX, root, real);
}
