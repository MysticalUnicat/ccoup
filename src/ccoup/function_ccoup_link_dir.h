// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_link_entry.h"
#include "function_ccoup_original_path.h"
/* Make a real directory in c->base in place of the link to it, with links to what is in it.
 * Those are not looked at, as one can be the mount that this save was made in. next is what
 * is needed from it, for a directory that can be passed but not listed. */
static int ccoup_link_dir(const struct ccoup_check *c, const char *path, const char *next) {
  char from[PATH_MAX], to[PATH_MAX], name[NAME_MAX + 1];
  int rc = ccoup_original_path(from, c, path);
  if (!rc && snprintf(to, sizeof to, "%s%s", c->base, path) >= PATH_MAX) {
    rc = -ENAMETOOLONG;
  }
  if (rc) {
    return rc;
  }
  DIR *d = opendir(from);
  if (!d && errno != EACCES) {
    return -errno;
  }
  if (*path && (unlink(to) != 0 || mkdir(to, 0700) != 0)) {
    rc = -errno;
  }
  struct dirent *e;
  while (d && !rc && (e = readdir(d))) {
    if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
      rc = ccoup_link_entry(c, path, e->d_name);
    }
  }
  next += strspn(next, "/");
  if (!d && !rc && *next) {
    snprintf(name, sizeof name, "%.*s", (int)strcspn(next, "/"), next);
    rc = ccoup_link_entry(c, path, name);
  }
  if (d) {
    closedir(d);
  }
  return rc;
}
