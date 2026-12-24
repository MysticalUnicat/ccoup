// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_find_block.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_refresh_includes.h"
#include "function_ccoup_start_edit.h"
/* Plan to bring back the files of declarations that were removed by an earlier save of a
 * view, if its text has them again. The rest of the save is planned on top of base. errors
 * gets those of other files, as ccoup_refresh_includes() gives them. Changes no file, nor
 * the view. */
static int ccoup_restore_removed(const struct ccoup_view *v, const struct ccoup_view *new,
                                 struct ccoup_change_list *base, struct ccoup_change_list *errors,
                                 struct ccoup_buf *reason) {
  char **names = NULL;
  size_t n_names = 0, cap = 0;
  int rc = 0;
  for (size_t i = 0; !rc && i < v->n_blocks; i++) {
    const struct ccoup_view_block *b = &v->blocks[i];
    if (!b->removed || !ccoup_find_block(new, b->marker)) {
      continue;
    }
    if (ccoup_file_present(ccoup_project_path, NULL, b->path)) {
      ccoup_buf_printf(reason, "%s was removed, and there is a new one now\n", b->marker);
      rc = -ESTALE;
    }
    struct ccoup_edit e = {.old = (struct ccoup_view_block *)b, .marker = b->marker};
    ccoup_start_edit(&e, NULL);
    if (!rc) {
      rc = ccoup_change_set(base, b->path, b->removed);
    }
    if (!rc && b->removed_header) {
      rc = ccoup_change_set(base, e.header, b->removed_header);
    }
    if (!rc && !ccoup_add_string(&names, &n_names, &cap, b->name)) {
      rc = -ENOMEM;
    }
  }
  if (!rc) {
    rc = ccoup_refresh_includes(base, names, n_names, errors);
  }
  ccoup_free_strings(names, n_names);
  return rc;
}
