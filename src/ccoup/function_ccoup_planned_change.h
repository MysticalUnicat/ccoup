// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_planned_file.h"
#include "function_ccoup_nearest_dir.h"
#include "function_ccoup_unmount_dir.h"
/* Find what a save is going to do to the file that a path leads to, or NULL. The directory
 * and the name decide, also of what a link leads to, as the file need not be there yet. */
static const struct ccoup_change *ccoup_planned_change(const struct ccoup_check *c, const char *path) {
  static const struct ccoup_change missing = {0};
  char at[PATH_MAX], dir[PATH_MAX], target[PATH_MAX];
  if (snprintf(at, sizeof at, "%s", path) >= PATH_MAX) {
    return NULL;
  }
  for (int links = 0; links <= 40; links++) {
    struct stat st;
    const char *rest = ccoup_nearest_dir(&st, AT_FDCWD, at);
    snprintf(dir, sizeof dir, "%.*s", (int)(rest - at), at);
    if (ccoup_unmount_dir(&st, *dir ? dir : ".", rest)) {
      return &missing; /* asking the mount for it could wait for this save */
    }
    for (size_t i = 0; i < c->n_files; i++) {
      const struct ccoup_planned_file *f = &c->files[i];
      if (f->dev == st.st_dev && f->ino == st.st_ino && strcmp(f->rest, rest) == 0) {
        return f->change;
      }
    }
    ssize_t n = readlink(at, target, sizeof target - 1);
    if (n < 0) {
      return NULL;
    }
    target[n] = '\0';
    if (snprintf(at, sizeof at, "%s%s", *target == '/' ? "" : dir, target) >= PATH_MAX) {
      return NULL;
    }
  }
  return NULL;
}
