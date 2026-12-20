// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_link_dir.h"
#include "function_ccoup_make_temp_dir.h"
#include "function_ccoup_reach.h"
/* Make the directory to check in, with the planned changes. If this fails, it can still be
 * there if c->base is not empty. */
static int ccoup_start_check(struct ccoup_check *c, const struct ccoup_change_list *plan) {
  char dir[PATH_MAX], path[PATH_MAX], real[PATH_MAX];
  int rc = ccoup_make_temp_dir(dir);
  if (rc) {
    return rc;
  }
  if (!realpath(dir, c->base)) {
    rc = -errno;
    rmdir(dir);
    c->base[0] = '\0';
    return rc;
  }
  ssize_t size = readlink(ccoup_project_path, c->root, sizeof c->root - 1);
  if (size < 0) {
    return -errno;
  }
  c->root[size] = '\0';
  rc = ccoup_link_dir(c, "", c->root);
  if (!rc) {
    rc = ccoup_reach(c, c->root, real);
  }
  for (size_t i = 0; !rc && i < plan->n; i++) {
    const char *file = plan->v[i].path;
    if (snprintf(path, sizeof path, "%s/%.*s", c->root, (int)(strrchr(file, '/') - file), file) >= PATH_MAX) {
      return -ENAMETOOLONG;
    }
    rc = ccoup_reach(c, path, real);
    rc = rc == -ENOENT ? 0 : rc; /* it will be made */
  }
  if (!rc && snprintf(path, sizeof path, "%s%s", c->base, c->root) >= PATH_MAX) {
    rc = -ENAMETOOLONG;
  }
  /* All of these directories are real now, so this leaves the project alone. */
  int fd = rc ? -1 : open(path, O_RDONLY | O_DIRECTORY);
  if (!rc) {
    rc = fd < 0 ? -errno : ccoup_apply_changes(fd, plan);
  }
  if (fd >= 0) {
    close(fd);
  }
  return rc;
}
