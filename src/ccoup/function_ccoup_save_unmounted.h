// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_close_db.h"
#include "function_ccoup_find_query.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_new_content_view.h"
#include "function_ccoup_open_db.h"
#include "function_ccoup_print_current.h"
#include "function_ccoup_save_view.h"
#include "function_ccoup_view_path.h"
/* Save a view without a mount, and print what that did. Nothing remembers the view, so it
 * is made again: if that gives the same id, nothing has changed. hash is empty if the view
 * is from a mount. */
static int ccoup_save_unmounted(const struct ccoup_buf *text, const char *id, char query[NAME_MAX + 1],
                                const struct ccoup_settings *settings, const char *hash) {
  char path[PATH_MAX];
  /* Others that save wait here until this process ends. */
  if (flock(ccoup_root_fd, LOCK_EX) != 0) {
    perror("cannot lock the project");
    return 1;
  }
  ccoup_open_db(CCOUP_DB_QUERY);
  if (*hash && !ccoup_find_query(query, hash)) {
    ccoup_close_db();
    return 1;
  }
  if (!ccoup_view_path(path, query, settings)) {
    fprintf(stderr, "there is no query \"%s\"\n", query);
    ccoup_close_db();
    return 1;
  }
  int rc;
  struct ccoup_view *v = ccoup_new_content_view(query, settings, &rc);
  if (v && strcmp(v->id, id) != 0) {
    fprintf(stderr, "the files, the declarations in the view or the -D options have changed since it was read%s\n",
            *hash ? "" : ", or it is from a mount that is gone");
    rc = -ESTALE;
  } else if (v) {
    ccoup_keep_view(v);
    rc = ccoup_save_view(text, 0);
    if (!rc) {
      fputs(v->report, stdout);
    } else {
      fprintf(stderr, "%s%s", v->reason ? v->reason : strerror(-rc), v->reason ? "" : "\n");
    }
    v = NULL;
    if (rc == -ESTALE) { /* someone else changed a file just now */
      int new_rc;
      v = ccoup_new_content_view(query, settings, &new_rc);
    }
  } else {
    fprintf(stderr, "%s\n", strerror(-rc));
  }
  if (v) {
    ccoup_print_current(&v->text);
  }
  ccoup_free_view(v);
  ccoup_close_db();
  return rc != 0;
}
