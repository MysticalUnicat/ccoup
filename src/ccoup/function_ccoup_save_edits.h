// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_append_report.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_check_files.h"
#include "function_ccoup_check_levels.h"
#include "function_ccoup_check_unmanaged.h"
#include "function_ccoup_find_block.h"
#include "function_ccoup_find_moved.h"
#include "function_ccoup_free_blocks.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_is_gone.h"
#include "function_ccoup_move_view.h"
#include "function_ccoup_note_files.h"
#include "function_ccoup_plan_managed.h"
#include "function_ccoup_plan_unmanaged.h"
#include "function_ccoup_restore_removed.h"
#include "function_ccoup_set_save_error.h"
#include "function_ccoup_split_view.h"
/* Write what was changed in the text of a view back to the files. Either all of
 * it is saved, or nothing and reason says why. v->report then tells what was done. */
static int ccoup_save_edits(struct ccoup_view *v, const char *text, size_t len, struct ccoup_buf *reason) {
  struct ccoup_view new = {0};
  struct ccoup_change_list plan = {0}, plan_u = {0}, before = {0};
  struct ccoup_edit *managed = NULL, *unmanaged = NULL;
  struct ccoup_buf *errors = NULL, errors_u = {0}, report = {0};
  size_t n_managed = 0, n_unmanaged = 0, n_removed = 0;
  int rc = ccoup_check_files(v, reason);
  if (!rc) {
    rc = ccoup_split_view(&new, v, text, len, reason);
  }
  /* Before anything is written, also by bringing back what was removed. */
  if (!rc) {
    rc = ccoup_check_levels(v, &new, reason);
  }
  if (!rc) {
    rc = ccoup_restore_removed(v, &new, &before, reason);
  }
  size_t n_max = new.n_blocks + v->n_blocks + 1;
  if (!rc && (!(managed = calloc(n_max, sizeof *managed)) || !(unmanaged = calloc(n_max, sizeof *unmanaged)) ||
              !(errors = calloc(n_max, sizeof *errors)))) {
    rc = -ENOMEM;
  }
  for (size_t i = 0; !rc && i < new.n_blocks; i++) {
    struct ccoup_view_block *b = &new.blocks[i];
    struct ccoup_view_block *old = ccoup_find_block(v, b->marker);
    if (old && (old->level != CCOUP_FULL || strcmp(old->text, b->text) == 0)) {
      continue; /* what is not shown in full is as it was */
    }
    int is_managed = strncmp(b->marker, "unmanaged ", 10) != 0;
    if (!old && is_managed) {
      old = ccoup_find_moved(v, &new, b->marker);
    }
    for (size_t j = 0; j < n_managed; j++) {
      if (old && managed[j].old == old) {
        old = NULL; /* the first one that can be it is */
      }
    }
    if (!old && !is_managed) {
      ccoup_buf_printf(reason, "%s was not in this view\n", b->marker);
      rc = -EINVAL;
    }
    struct ccoup_edit *e = is_managed ? &managed[n_managed++] : &unmanaged[n_unmanaged++];
    *e = (struct ccoup_edit){.old = old, .marker = b->marker, .text = b->text};
  }
  /* Declarations that are missing from the text are left alone, except for those
   * that a view is about and shows in full. */
  for (size_t i = 0; !rc && i < v->n_blocks; i++) {
    struct ccoup_view_block *b = &v->blocks[i];
    int is_gone = b->is_target && b->level == CCOUP_FULL && ccoup_is_gone(b, &new);
    for (size_t j = 0; j < n_managed; j++) {
      is_gone &= managed[j].old != b;
    }
    if (is_gone && b->name) {
      managed[n_managed + n_removed++] = (struct ccoup_edit){.old = b, .marker = b->marker};
    } else if (is_gone && b->text[0]) {
      unmanaged[n_unmanaged++] = (struct ccoup_edit){.old = b, .marker = b->marker, .text = ""};
    }
  }
  if (!rc) {
    rc = ccoup_plan_managed(managed, n_managed, n_removed, &plan, errors, reason);
  }
  if (!rc) {
    rc = ccoup_plan_unmanaged(v, unmanaged, n_unmanaged, &plan_u, reason);
  }
  for (size_t i = 0; !rc && i < plan_u.n; i++) {
    rc = ccoup_change_set(&plan, plan_u.v[i].path, plan_u.v[i].text);
  }
  if (!rc && n_unmanaged) {
    rc = ccoup_check_unmanaged(managed, n_managed, unmanaged, n_unmanaged, &plan, &errors_u, reason);
  }
  if (!rc) {
    rc = ccoup_note_files(&before, &plan);
  }
  if (!rc) {
    rc = ccoup_apply_changes(ccoup_root_fd, &plan);
  }
  for (size_t i = 0; !rc && i < n_managed; i++) {
    rc = ccoup_set_save_error(managed[i].path, errors[i].len ? errors[i].data : "");
  }
  for (size_t i = n_managed; !rc && i < n_managed + n_removed; i++) {
    managed[i].old->removed = managed[i].removed;
    managed[i].old->removed_header = managed[i].removed_header;
    managed[i].removed = managed[i].removed_header = NULL;
    rc = ccoup_set_save_error(managed[i].old->path, "");
  }
  for (size_t i = 0; managed && i < n_managed + n_removed; i++) {
    free(managed[i].removed);
    free(managed[i].removed_header);
  }
  if (!rc) {
    rc = ccoup_move_view(v, managed, n_managed, unmanaged, n_unmanaged);
  }
  if (!rc) {
    rc = ccoup_buf_str(&report, "");
  }
  if (!rc) {
    rc = ccoup_append_report(&report, &before);
  }
  for (size_t i = 0; !rc && i < n_managed; i++) {
    for (const char *s = errors[i].len ? errors[i].data : ""; !rc && *s; s += *s == '\n') {
      size_t n = strcspn(s, "\n");
      rc = ccoup_buf_printf(&report, "error %s: %.*s\n", managed[i].marker, (int)n, s);
      s += n;
    }
  }
  if (!rc && errors_u.len) {
    rc = ccoup_buf_str(&report, errors_u.data);
  }
  if (!rc) {
    free(v->report);
    v->report = report.data;
  } else {
    free(report.data);
  }
  for (size_t i = 0; i < n_managed && errors; i++) {
    free(errors[i].data);
  }
  free(errors);
  free(errors_u.data);
  free(managed);
  free(unmanaged);
  ccoup_free_change_list(&plan);
  ccoup_free_change_list(&plan_u);
  ccoup_free_change_list(&before);
  ccoup_free_blocks(&new);
  return rc;
}
