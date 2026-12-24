// ccoup
#pragma once
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_module_name.h"
#include "function_ccoup_is_unmanaged_path.h"
#include "function_ccoup_skip_dir.h"
/* What a path of the project is below /query/errors: CCOUP_V_ERRORS_FILE for a .c or .h file
 * right in a module or anywhere in src/unmanaged, CCOUP_V_ERRORS_DIR for a directory that leads
 * to one, else CCOUP_V_NONE. Below those of the modules, links do not count, as for views. */
static enum ccoup_vkind ccoup_errors_kind(const char *path) {
  const char *in_src = ccoup_skip_dir(path, "src"), *rest = in_src ? in_src : ccoup_skip_dir(path, "include");
  if ((!rest && strcmp(path, "src") != 0 && strcmp(path, "include") != 0) || strstr(path, "/.")) {
    return CCOUP_V_NONE;
  }
  const char *below = rest ? strchr(rest, '/') : NULL; /* the module */
  int is_unmanaged = strcmp(path, "src/unmanaged") == 0 || ccoup_is_unmanaged_path(path);
  if (rest && !is_unmanaged) {
    char module[NAME_MAX + 1];
    snprintf(module, sizeof module, "%.*s", (int)strcspn(rest, "/"), rest);
    if (!ccoup_is_module_name(module) || (below && strchr(below + 1, '/'))) {
      return CCOUP_V_NONE;
    }
  }
  struct stat st;
  if (fstatat(ccoup_root_fd, path, &st, below ? AT_SYMLINK_NOFOLLOW : 0)) {
    return CCOUP_V_NONE;
  }
  if (S_ISREG(st.st_mode)) {
    const char *dot = below ? strrchr(below, '.') : NULL;
    return dot && (!strcmp(dot, ".c") || !strcmp(dot, ".h")) ? CCOUP_V_ERRORS_FILE : CCOUP_V_NONE;
  }
  if (!S_ISDIR(st.st_mode) || (below && !is_unmanaged)) {
    return CCOUP_V_NONE;
  }
  struct dirent **list;
  int count = scandirat(ccoup_root_fd, path, &list, NULL, NULL), is_found = 0;
  if (count < 0) {
    return CCOUP_V_NONE;
  }
  for (int i = 0; i < count; i++) {
    char inner[PATH_MAX];
    is_found = is_found || (snprintf(inner, sizeof inner, "%s/%s", path, list[i]->d_name) < PATH_MAX &&
                            ccoup_errors_kind(inner) != CCOUP_V_NONE);
    free(list[i]);
  }
  free(list);
  return is_found ? CCOUP_V_ERRORS_DIR : CCOUP_V_NONE;
}
