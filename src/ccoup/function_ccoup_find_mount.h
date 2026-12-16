// ccoup
#pragma once
#include <limits.h>
#include <mntent.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_project_id.h"
/* Find where the open project is mounted. dir is the path it was opened with, which can
 * be a mount itself. */
static int ccoup_find_mount(char *out, size_t size, const char *dir) {
  char id[64], got[64], path[PATH_MAX];
  ssize_t n = readlinkat(ccoup_root_fd, "query/.ccoup", got, sizeof got);
  if (n > 8 && strncmp(got, "project ", 8) == 0) {
    return snprintf(out, size, "%s", dir) < (int)size;
  }
  FILE *f = ccoup_project_id(id) ? setmntent("/proc/self/mounts", "r") : NULL;
  struct mntent *m;
  int found = 0;
  while (f && !found && (m = getmntent(f))) {
    if (strcmp(m->mnt_type, "fuse.ccoup") != 0) {
      continue;
    }
    snprintf(path, sizeof path, "%s/query/.ccoup", m->mnt_dir);
    n = readlink(path, got, sizeof got);
    found =
      n == (ssize_t)strlen(id) && strncmp(got, id, (size_t)n) == 0 && snprintf(out, size, "%s", m->mnt_dir) < (int)size;
  }
  if (f) {
    endmntent(f);
  }
  return found;
}
