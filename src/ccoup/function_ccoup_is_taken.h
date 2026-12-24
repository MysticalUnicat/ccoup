// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_decl_path.h"
#include "function_ccoup_file_present.h"
/* Whether its module already has a declaration like an edited one, other than
 * that itself, in base or else as the files are now. */
static int ccoup_is_taken(const struct ccoup_edit *e, const struct ccoup_change_list *base) {
  static const char *const places[][2] = {
    {"src",     "c"},
    {"src",     "h"},
    {"include", "h"}
  };
  char path[PATH_MAX];
  for (size_t i = 0; i < sizeof places / sizeof *places; i++) {
    ccoup_decl_path(path, places[i][0], e->module, e->type, e->name, *places[i][1]);
    if (ccoup_file_present(ccoup_project_path, base, path) && (!e->old || strcmp(path, e->old->path) != 0) &&
        strcmp(path, e->old_header) != 0) {
      return 1;
    }
  }
  return 0;
}
