// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
/* Find the directory of a file, or the nearest one above it if that is still to be made.
 * Returns the rest of path. A relative path starts at the directory dir_fd. */
static const char *ccoup_nearest_dir(struct stat *st, int dir_fd, const char *path) {
  char dir[PATH_MAX];
  snprintf(dir, sizeof dir, "%s", path);
  for (char *s; (s = strrchr(dir, '/')); *s = '\0') {
    s[1] = '\0';
    if (fstatat(dir_fd, dir, st, 0) == 0) {
      return path + (s - dir) + 1;
    }
  }
  if (fstatat(dir_fd, ".", st, 0) != 0) {
    memset(st, 0, sizeof *st);
  }
  return path;
}
