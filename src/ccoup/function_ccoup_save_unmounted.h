// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_check_view.h"
#include "function_ccoup_close_db.h"
#include "function_ccoup_find_query.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_new_content_view.h"
#include "function_ccoup_open_db.h"
#include "function_ccoup_print_current.h"
#include "function_ccoup_print_refused.h"
#include "function_ccoup_save_view.h"
#include "function_ccoup_view_path.h"
/* Save a view without a mount, and print what that did; or with is_check, what it would do.
 * Nothing remembers the view, so it is made again: if that gives the same id, nothing has
 * changed. hash is empty if the view is from a mount. Returns the exit status: for a save 1
 * if it was not saved, for a check 1 if it would be refused, and 2 if it cannot be checked. */
static int ccoup_save_unmounted(const struct ccoup_buf *text, const char *id, char query[NAME_MAX + 1],
                                const struct ccoup_settings *settings, const char *hash, int is_check) {
  char path[PATH_MAX];
  struct ccoup_buf reason = {0};
  /* Others that save or check wait here until this process ends. */
  if (flock(ccoup_root_fd, LOCK_EX) != 0) {
    perror("cannot lock the project");
    return is_check ? 2 : 1;
  }
  ccoup_open_db(CCOUP_DB_QUERY);
  int found = *hash ? ccoup_find_query(query, hash, &reason) : 1, rc = found < 0 ? found : 0, is_refused = 0;
  if (found > 0 && !ccoup_view_path(path, query, settings)) {
    ccoup_buf_printf(&reason, "there is no query \"%s\"\n", query);
    found = 0;
  }
  struct ccoup_view *v = found > 0 ? ccoup_new_content_view(query, settings, &rc) : NULL;
  if (v && strcmp(v->id, id) != 0) {
    ccoup_buf_printf(&reason,
                     "the files, the declarations in the view or the -D options have changed since it was read%s\n",
                     *hash ? "" : ", or it is from a mount that is gone");
    rc = -ESTALE;
  } else if (v) {
    ccoup_keep_view(v);
    rc = is_check ? ccoup_check_view(text, id) : ccoup_save_view(text, 0);
    if (!rc) {
      fputs(is_check ? v->checked : v->report, stdout);
      is_refused = is_check && strncmp(v->checked, "refused ", 8) == 0;
    } else if (!is_check) {
      ccoup_buf_printf(&reason, "%s%s", v->reason ? v->reason : strerror(-rc), v->reason ? "" : "\n");
    } else {
      fprintf(stderr, "%s\n", strerror(-rc));
    }
    v = NULL;
    if (rc == -ESTALE && !is_check) { /* someone else changed a file just now */
      int new_rc;
      v = ccoup_new_content_view(query, settings, &new_rc);
    }
  } else if (found) {
    fprintf(stderr, "%s\n", strerror(-rc));
  } else {
    rc = -EINVAL;
  }
  if (reason.len && is_check) {
    ccoup_print_refused(reason.data);
  } else if (reason.len) {
    fputs(reason.data, stderr);
  }
  /* A check does not print the view as it is now; ccoup query does. */
  if (v && !is_check) {
    ccoup_print_current(&v->text);
  }
  ccoup_free_view(v);
  ccoup_close_db();
  is_refused |= reason.len > 0;
  free(reason.data);
  return !is_check ? rc != 0 : is_refused ? 1 : rc ? 2 : 0;
}
