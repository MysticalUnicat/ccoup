// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_file.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_find_block.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_note_files.h"
#include "function_ccoup_refresh_includes.h"
#include "function_ccoup_start_edit.h"
/* Bring back the files of declarations that were removed by an earlier save of a
 * view, if its text has them again. before gets the texts of the files that change. */
static int ccoup_restore_removed(struct ccoup_view *v, const struct ccoup_view *new, struct ccoup_change_list *before,
                                 struct ccoup_buf *reason) {
  struct ccoup_change_list plan = {0};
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
    ccoup_start_edit(&e);
    if (!rc) {
      rc = ccoup_change_set(&plan, b->path, b->removed);
    }
    if (!rc && b->removed_header) {
      rc = ccoup_change_set(&plan, e.header, b->removed_header);
    }
    if (!rc && !ccoup_add_string(&names, &n_names, &cap, b->name)) {
      rc = -ENOMEM;
    }
  }
  if (!rc) {
    rc = ccoup_refresh_includes(&plan, names, n_names);
  }
  ccoup_free_strings(names, n_names);
  if (!rc) {
    rc = ccoup_note_files(before, &plan);
  }
  if (!rc) {
    rc = ccoup_apply_changes(ccoup_root_fd, &plan);
  }
  for (size_t i = 0; !rc && i < v->n_blocks; i++) {
    struct ccoup_view_block *b = &v->blocks[i];
    if (!b->removed || !ccoup_find_block(new, b->marker)) {
      continue;
    }
    free(b->removed);
    free(b->removed_header);
    b->removed = b->removed_header = NULL;
    rc = ccoup_add_file(v, b->path);
  }
  ccoup_free_change_list(&plan);
  return rc;
}
