// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_link_tree.h"
#include "function_ccoup_remove_copy.h"
/* Make a temporary copy of the project with the planned changes in it, and write its path
 * to dir. It has links to the files that do not change; if is_whole is set, also to all
 * that is not in src or include. If this fails, nothing is left of it. */
static int ccoup_make_copy(char dir[PATH_MAX], const struct ccoup_change_list *plan, int is_whole) {
  const char *tmp = getenv("TMPDIR");
  char from[PATH_MAX], to[PATH_MAX + NAME_MAX + 2];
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
  DIR *d = is_whole && !rc ? opendir(ccoup_project_path) : NULL;
  struct dirent *e;
  while (d && !rc && (e = readdir(d))) {
    const char *name = e->d_name;
    if (!strcmp(name, ".") || !strcmp(name, "..") || !strcmp(name, "src") || !strcmp(name, "include")) {
      continue;
    }
    snprintf(from, sizeof from, "%s/%s", ccoup_project_path, name);
    snprintf(to, sizeof to, "%s/%s", dir, name);
    if (symlink(from, to) != 0) {
      rc = -errno;
    }
  }
  if (d) {
    closedir(d);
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
