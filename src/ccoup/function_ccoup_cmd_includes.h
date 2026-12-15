// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_find_includes.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_read_file.h"
static int ccoup_cmd_includes(const char *project, const char *file, char **defines, size_t n_defines) {
  struct ccoup_include_list l = {.project = project};
  struct ccoup_buf text = {0};
  char path[PATH_MAX];
  int rc = snprintf(path, sizeof path, "%s/%s", project, file) < PATH_MAX ? ccoup_read_file(&text, AT_FDCWD, path)
                                                                          : -ENAMETOOLONG;
  if (!rc) {
    rc = ccoup_find_includes(&l, file, &text, defines, n_defines);
  }
  free(text.data);
  for (size_t i = 0; i < l.n; i++) {
    printf("#include %s\n", l.v[i]);
  }
  for (size_t i = 0; i < l.n_unknown; i++) {
    fprintf(stderr, "%s/%s: nothing declares %s\n", project, file, l.unknown[i]);
  }
  if (rc < 0) {
    fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
  }
  if (l.n_unknown) {
    rc = 1;
  }
  ccoup_free_include_list(&l);
  return rc ? 1 : 0;
}
