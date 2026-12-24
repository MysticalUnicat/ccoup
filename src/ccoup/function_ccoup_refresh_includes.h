// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_append_decl_text.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_change_lookup.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_compose.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_is_unmanaged_path.h"
#include "function_ccoup_list_managed.h"
#include "function_ccoup_new_errors.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_read_planned.h"
#include "function_ccoup_same_includes.h"
/* Plan new #include lines for the other managed files that mention a name whose
 * header was added, moved or removed. They are as they are in plan->base, or else as they
 * are now. If errors is not NULL, it gets the errors in the code of each file that was looked
 * at, that it does not have now, or NULL; and NULL for the files that plan edits itself. */
static int ccoup_refresh_includes(struct ccoup_change_list *plan, char **names, size_t n_names,
                                  struct ccoup_change_list *errors) {
  char **paths = NULL;
  size_t n = 0, cap = 0;
  int rc = n_names ? ccoup_list_managed(&paths, &n, &cap) : 0;
  /* Files that are only in the base, as they are brought back. */
  for (const struct ccoup_change_list *p = plan->base; !rc && n_names && p; p = p->base) {
    for (size_t i = 0; !rc && i < p->n; i++) {
      const char *path = p->v[i].path;
      if (p->v[i].text && !ccoup_is_unmanaged_path(path) && !ccoup_file_present(ccoup_project_path, NULL, path) &&
          ccoup_change_lookup(plan->base, path) == &p->v[i] && !ccoup_add_string(&paths, &n, &cap, path)) {
        rc = -ENOMEM;
      }
    }
  }
  for (size_t i = 0; i < n; i++) {
    struct ccoup_buf file = {0}, text = {0}, out = {0}, found = {0}, now = {0}, now_text = {0}, now_out = {0},
                     now_found = {0}, new = {0};
    struct ccoup_include_list l = {.project = ccoup_project_path, .plan = plan};
    struct ccoup_include_list now_l = {.project = ccoup_project_path};
    int uses = 0, is_edited = ccoup_change_find(plan, paths[i]) != NULL;
    if (!rc && is_edited && errors) {
      rc = ccoup_change_set(errors, paths[i], NULL);
    }
    if (!rc && !is_edited) {
      rc = ccoup_read_planned(&file, plan, paths[i]);
    }
    for (size_t j = 0; !rc && file.len && j < n_names; j++) {
      uses |= ccoup_has_word(file.data, names[j]);
    }
    if (uses) {
      rc = ccoup_buf_str(&text, "");
      if (!rc) {
        rc = ccoup_append_decl_text(&text, file.data, file.len);
      }
      if (!rc) {
        rc = ccoup_compose(&l, &out, &found, paths[i], &file, text.data);
      }
      if (!rc && !ccoup_same_includes(&l, &file)) {
        rc = ccoup_change_set(plan, paths[i], out.data);
      }
      /* Errors that it has now do not count; a file that is not there has none. */
      if (!rc && errors && found.len && ccoup_read_file(&now, ccoup_root_fd, paths[i]) == 0) {
        rc = ccoup_buf_str(&now_text, "");
        if (!rc) {
          rc = ccoup_append_decl_text(&now_text, now.data ? now.data : "", now.len);
        }
        if (!rc) {
          rc = ccoup_compose(&now_l, &now_out, &now_found, paths[i], &now, now_text.data);
        }
      }
      if (!rc && errors && found.len) {
        rc = ccoup_new_errors(&new, now_found.data, found.data);
      }
      if (!rc && errors) {
        rc = ccoup_change_set(errors, paths[i], new.len ? new.data : NULL);
      }
    }
    ccoup_free_include_list(&l);
    ccoup_free_include_list(&now_l);
    free(file.data);
    free(text.data);
    free(out.data);
    free(found.data);
    free(now.data);
    free(now_text.data);
    free(now_out.data);
    free(now_found.data);
    free(new.data);
    free(paths[i]);
  }
  free(paths);
  return rc;
}
