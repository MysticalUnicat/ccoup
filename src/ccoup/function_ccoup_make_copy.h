// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_link_tree.h"
#include "function_ccoup_remove_copy.h"
/* Make a temporary copy of src and include with the planned changes in it, and write its
 * path to dir. It has links to the files that do not change. If this fails, nothing is left
 * of it. */
static int ccoup_make_copy(char dir[PATH_MAX], const struct ccoup_change_list *plan) {
  char from[PATH_MAX], to[PATH_MAX + 16];
  const char *tmp = getenv("TMPDIR");
  snprintf(dir, PATH_MAX, "%s/ccoup-XXXXXX", tmp && *tmp ? tmp : "/tmp");
  if (!mkdtemp(dir)) {
    return -errno;
  }
  int rc = 0;
  for (int i = 0; !rc && i < 2; i++) {
    snprintf(from, sizeof from, "%s/%s", ccoup_project_path, i ? "include" : "src");
    snprintf(to, sizeof to, "%s/%s", dir, i ? "include" : "src");
    if (access(from, F_OK) == 0) {
      rc = ccoup_link_tree(from, to, 1);
    }
  }
  /* Links are replaced by new files, so this leaves the project alone. */
  int fd = rc ? -1 : open(dir, O_RDONLY | O_DIRECTORY);
  if (!rc) {
    rc = fd < 0 ? -errno : ccoup_apply_changes(fd, plan);
  }
  if (fd >= 0) {
    close(fd);
  }
  if (rc) {
    ccoup_remove_copy(dir);
  }
  return rc;
}
