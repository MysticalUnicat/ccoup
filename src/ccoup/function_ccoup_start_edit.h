// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_code_until.h"
#include "function_ccoup_decl_path.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_module_of.h"
#include "function_ccoup_place_edit.h"
#include "function_ccoup_read_marker.h"
#include "function_ccoup_skip_word.h"
/* Fill in an edit from its marker, or from what it has become since. The files are as they
 * are in base, or else as they are now. */
static void ccoup_start_edit(struct ccoup_edit *e, const struct ccoup_change_list *base) {
  char module[NAME_MAX + 1], header[PATH_MAX];
  ccoup_read_marker(e->marker, e->module, e->type, e->name);
  if (e->old) {
    const char *path = e->old->path;
    snprintf(e->type, sizeof e->type, "%s", e->old->type);
    snprintf(e->name, sizeof e->name, "%s", e->old->name);
    e->is_static = strncmp(path, "src/", 4) == 0 && path[strlen(path) - 1] == 'h';
    ccoup_module_of(module, sizeof module, path);
    ccoup_decl_path(header, "include", module, e->type, e->name, 'h');
    if (path[strlen(path) - 1] == 'c' && ccoup_file_present(ccoup_project_path, base, header)) {
      snprintf(e->old_header, sizeof e->old_header, "%s", header);
    }
  } else {
    const char *code = ccoup_code_start(e->text), *end = ccoup_code_until(code, "{;=(");
    e->is_static = end && ccoup_skip_word(code, end, "static") != NULL;
  }
  ccoup_place_edit(e);
}
