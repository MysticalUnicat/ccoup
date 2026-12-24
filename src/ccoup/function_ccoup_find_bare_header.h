// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_decl_path.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
/* Fill in the header of a new function or global, if it has one already, in any
 * module, in base or else as the files are now. That of an unmanaged one may have been
 * written by hand. */
static int ccoup_find_bare_header(struct ccoup_edit *e, const struct ccoup_change_list *base) {
  char **v = NULL, path[PATH_MAX], code[PATH_MAX];
  size_t n = 0, cap = 0;
  if (strcmp(e->type, "function") != 0 && strcmp(e->type, "global") != 0) {
    return 0;
  }
  int rc = ccoup_list_modules(ccoup_project_path, &v, &n, &cap);
  for (size_t i = 0; i < n; i++) {
    int is_near = strcmp(v[i], e->module) == 0;
    ccoup_decl_path(path, "include", v[i], e->type, e->name, 'h');
    ccoup_decl_path(code, "src", v[i], e->type, e->name, 'c');
    if (ccoup_file_present(ccoup_project_path, base, path) && !ccoup_file_present(ccoup_project_path, base, code) &&
        (is_near || !e->old_header[0])) {
      snprintf(e->old_header, sizeof e->old_header, "%s", path);
    }
  }
  ccoup_free_strings(v, n);
  return rc;
}
