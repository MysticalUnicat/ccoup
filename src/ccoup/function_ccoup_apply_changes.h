// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "ccoup/global_ccoup_last_change.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_write_temp.h"
/* Make the planned changes in the project, or in a copy of it: dir_fd is its directory.
 * All new texts are written before the first file is replaced, so a full disk does no
 * harm. */
static int ccoup_apply_changes(int dir_fd, const struct ccoup_change_list *plan) {
  char temp[PATH_MAX];
  int rc = 0;
  size_t n = 0;
  for (; !rc && n < plan->n; n++) {
    const struct ccoup_change *c = &plan->v[n];
    snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
    if (c->text) {
      rc = ccoup_write_temp(dir_fd, temp, c->path, c->text);
    }
  }
  for (size_t i = 0; i < n; i++) {
    const struct ccoup_change *c = &plan->v[i];
    snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
    if (c->text && (rc || renameat(dir_fd, temp, dir_fd, c->path) != 0)) {
      if (!rc) {
        rc = -errno;
      }
      unlinkat(dir_fd, temp, 0);
    }
  }
  for (size_t i = 0; !rc && i < plan->n; i++) {
    if (!plan->v[i].text && unlinkat(dir_fd, plan->v[i].path, 0) != 0 && errno != ENOENT) {
      rc = -errno;
    }
  }
  clock_gettime(CLOCK_REALTIME, &ccoup_last_change);
  return rc;
}
