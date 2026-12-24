// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_compose.h"
#include "function_ccoup_compose_header.h"
#include "function_ccoup_find_bare_header.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_identify.h"
#include "function_ccoup_is_module.h"
#include "function_ccoup_is_taken.h"
#include "function_ccoup_place_edit.h"
#include "function_ccoup_plan_removal.h"
#include "function_ccoup_read_planned.h"
#include "function_ccoup_refresh_includes.h"
#include "function_ccoup_start_edit.h"
/* Plan the files for the edits of managed declarations. After the n edits that
 * have a text come n_removed that do not. errors gets the errors in the code of
 * each edit, and file_errors, if not NULL, those of other files whose #include lines are
 * worked out again, as ccoup_refresh_includes() gives them. The files are as they are in
 * plan->base, or else as they are now. */
static int ccoup_plan_managed(struct ccoup_edit *edits, size_t n, size_t n_removed, struct ccoup_change_list *plan,
                              struct ccoup_buf *errors, struct ccoup_change_list *file_errors,
                              struct ccoup_buf *reason) {
  const struct ccoup_change_list *base = plan->base;
  char **names = NULL;
  size_t n_names = 0, cap_names = 0;
  int rc = 0;
  /* First guess from the markers, so that the edits can use each other. */
  for (size_t i = 0; !rc && i < n; i++) {
    ccoup_start_edit(&edits[i], base);
    if (!ccoup_is_module(edits[i].module)) {
      ccoup_buf_printf(reason,
                       "there is no module %s; make the directory src/%s "
                       "for it first\n",
                       edits[i].module, edits[i].module);
      rc = -EINVAL;
    } else {
      rc = ccoup_change_set(plan, edits[i].path, edits[i].text);
    }
  }
  for (size_t i = 0; !rc && i < n; i++) {
    rc = ccoup_identify(&edits[i], plan, reason);
    if (!rc && !edits[i].old) {
      rc = ccoup_find_bare_header(&edits[i], base);
    }
    ccoup_place_edit(&edits[i]);
  }
  ccoup_free_change_list(plan);
  plan->base = base;

  for (size_t i = n; !rc && i < n + n_removed; i++) {
    rc = ccoup_plan_removal(&edits[i], plan);
    if (!rc && !ccoup_add_string(&names, &n_names, &cap_names, edits[i].old->name)) {
      rc = -ENOMEM;
    }
  }
  for (size_t i = 0; !rc && i < n; i++) {
    struct ccoup_edit *e = &edits[i];
    if (ccoup_is_taken(e, base)) {
      ccoup_buf_printf(reason, "%s %s already exists in %s, but not in this view\n", e->type, e->name, e->module);
      rc = -EEXIST;
    }
    for (size_t j = 0; !rc && j < i; j++) {
      if (!strcmp(e->type, edits[j].type) && !strcmp(e->name, edits[j].name) && !strcmp(e->module, edits[j].module)) {
        ccoup_buf_printf(reason, "%s %s is defined twice\n", e->type, e->name);
        rc = -EINVAL;
      }
    }
    if (!rc && e->is_moved && e->old_header[0]) {
      rc = ccoup_change_set(plan, e->old_header, NULL);
    }
    if (!rc && e->is_moved && e->old) {
      rc = ccoup_change_set(plan, e->old->path, NULL);
      if (!rc && !ccoup_add_string(&names, &n_names, &cap_names, e->old->name)) {
        rc = -ENOMEM;
      }
    }
    if (!rc && e->is_moved && !ccoup_add_string(&names, &n_names, &cap_names, e->name)) {
      rc = -ENOMEM;
    }
  }
  for (size_t i = 0; !rc && i < n; i++) {
    rc = ccoup_change_set(plan, edits[i].path, edits[i].text);
    if (!rc && edits[i].header[0]) {
      rc = ccoup_change_set(plan, edits[i].header, "");
    }
  }
  for (size_t i = 0; !rc && i < n; i++) {
    if (edits[i].header[0]) {
      rc = ccoup_compose_header(&edits[i], plan, reason);
    }
  }
  /* The texts in the plan must stay raw until all of this is done. */
  struct ccoup_buf *out = calloc(n + 1, sizeof *out);
  if (!out) {
    rc = -ENOMEM;
  }
  for (size_t i = 0; !rc && i < n; i++) {
    struct ccoup_include_list l = {.project = ccoup_project_path, .plan = plan};
    struct ccoup_buf old = {0};
    if (edits[i].old) {
      rc = ccoup_read_planned(&old, base, edits[i].old->path);
    }
    if (!rc) {
      rc = ccoup_compose(&l, &out[i], &errors[i], edits[i].path, &old, edits[i].text);
    }
    ccoup_free_include_list(&l);
    free(old.data);
  }
  if (!rc) {
    rc = ccoup_refresh_includes(plan, names, n_names, file_errors);
  }
  for (size_t i = 0; i < n && out; i++) {
    if (!rc) {
      rc = ccoup_change_set(plan, edits[i].path, out[i].data);
    }
    free(out[i].data);
  }
  free(out);
  for (size_t i = 0; i < n_names; i++) {
    free(names[i]);
  }
  free(names);
  return rc;
}
