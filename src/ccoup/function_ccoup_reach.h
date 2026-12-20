// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_link_dir.h"
#include "function_ccoup_original_path.h"
#include "function_ccoup_skip_dir.h"
/* Follow a path in c->base, which starts with "/" there, and make real directories of those
 * on the way, so that ".." leads back to where changed files are, and not into the project.
 * Links of the project become links to the same place in c->base. Nothing else is walked.
 * real gets the path without links, also if the end of it is missing (-ENOENT). */
static int ccoup_reach(const struct ccoup_check *c, const char *path, char real[PATH_MAX]) {
  char todo[PATH_MAX], at[PATH_MAX], from[PATH_MAX], target[PATH_MAX], next[PATH_MAX];
  int links = 0;
  *real = '\0';
  if (snprintf(todo, sizeof todo, "%s", path) >= PATH_MAX) {
    return -ENAMETOOLONG;
  }
  for (;;) {
    char *s = todo + strspn(todo, "/");
    size_t n = strcspn(s, "/"), len = strlen(real);
    if (!n) {
      return 0;
    }
    if (n <= 2 && strncmp(s, "..", n) == 0) {
      if (n == 2 && len) {
        *strrchr(real, '/') = '\0';
      }
      memmove(todo, s + n, strlen(s + n) + 1);
      continue;
    }
    if (len + n + 2 > PATH_MAX) {
      return -ENAMETOOLONG;
    }
    snprintf(real + len, PATH_MAX - len, "/%.*s", (int)n, s);
    memmove(todo, s + n, strlen(s + n) + 1);
    struct stat st;
    int rc = ccoup_original_path(from, c, real);
    if (rc || snprintf(at, sizeof at, "%s%s", c->base, real) >= PATH_MAX) {
      return -ENAMETOOLONG;
    }
    if (lstat(at, &st) != 0) {
      len = strlen(real);
      return snprintf(real + len, PATH_MAX - len, "%s", todo) < (int)(PATH_MAX - len) ? -errno : -ENAMETOOLONG;
    }
    if (S_ISDIR(st.st_mode)) {
      continue;
    }
    ssize_t size = S_ISLNK(st.st_mode) ? readlink(at, target, sizeof target - 1) : -1;
    if (size < 0) {
      return *todo ? -ENOTDIR : 0; /* a changed file */
    }
    target[size] = '\0';
    if (strcmp(target, from) == 0) { /* not looked at before */
      size = readlink(from, target, sizeof target - 1);
      if (size < 0) {
        rc = ccoup_link_dir(c, real, todo);
        if (rc) {
          return rc == -ENOTDIR && !*todo ? 0 : rc;
        }
        continue;
      }
      target[size] = '\0';
      if (snprintf(next, sizeof next, "%s%s", *target == '/' ? c->base : "", target) >= PATH_MAX) {
        return -ENAMETOOLONG;
      }
      if (unlink(at) != 0 || symlink(next, at) != 0) {
        return -errno;
      }
      strcpy(target, next);
    }
    if (++links > 40) {
      return -ELOOP;
    }
    const char *rest = ccoup_skip_dir(target, c->base);
    if (rest) {
      *real = '\0';
    } else {
      *strrchr(real, '/') = '\0';
    }
    if (snprintf(next, sizeof next, "%s%s", rest ? rest : target, todo) >= PATH_MAX) {
      return -ENAMETOOLONG;
    }
    strcpy(todo, next);
  }
}
