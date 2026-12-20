// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_check_code.h"
#include "function_ccoup_checked_path.h"
#include "function_ccoup_end_check.h"
#include "function_ccoup_has_line.h"
#include "function_ccoup_lacks_header.h"
#include "function_ccoup_marker_at.h"
#include "function_ccoup_message_place.h"
#include "function_ccoup_start_check.h"
/* Check the unmanaged files that a save is going to change, as they will be. Refuses syntax
 * errors. errors gets lines for the report: names that nothing declares in changed code, and
 * files that cannot be checked because a header is missing. */
static int ccoup_check_unmanaged(const struct ccoup_edit *managed, size_t n_managed, const struct ccoup_edit *unmanaged,
                                 size_t n_unmanaged, const struct ccoup_change_list *plan, struct ccoup_buf *errors,
                                 struct ccoup_buf *reason) {
  struct ccoup_check c = {0};
  char file[PATH_MAX], missing[PATH_MAX];
  int is_refused = 0, rc = ccoup_start_check(&c, plan);
  if (rc) {
    ccoup_buf_printf(reason, "cannot make a temporary copy to check unmanaged code in: %s\n", strerror(-rc));
  }
  for (size_t i = 0; !rc && i < n_unmanaged; i++) {
    const char *path = unmanaged[i].old->path;
    if (i && strcmp(unmanaged[i - 1].old->path, path) == 0) {
      continue;
    }
    int line = 0, found = ccoup_check_code(&c, path);
    rc = found < 0 ? found : 0;
    int is_unchecked = found == 1 && ccoup_lacks_header(&c.messages);
    for (const char *s = found == 1 ? c.messages.data : "", *end; !rc && *s; s = end + (*end == '\n')) {
      end = s + strcspn(s, "\n");
      const char *message = ccoup_message_place(file, &line, &c, s);
      int n = (int)(end - message);
      const char *name = strncmp(message, "error in opening file ", 22) == 0 ? message + 22 : NULL;
      struct ccoup_buf out = {0};
      if (s == end || (is_unchecked && !name)) {
        continue;
      }
      const char *marker =
        is_unchecked ? NULL : ccoup_marker_at(managed, n_managed, unmanaged, n_unmanaged, file, line);
      if (is_unchecked) {
        snprintf(missing, sizeof missing, "%.*s", (int)(end - name), name);
        if (*missing == '/') { /* a link in the project led to it before the save */
          ccoup_checked_path(missing, &c, missing);
        }
        rc = ccoup_buf_printf(errors, "error %s: line %d: cannot find %s, so %s was not checked\n", file, line, missing,
                              path);
      } else if (*file) {
        rc = ccoup_buf_printf(&out, "%s: line %d: %.*s\n", marker ? marker : file, line, n, message);
      } else {
        rc = ccoup_buf_printf(&out, "%s: %.*s\n", path, n, message);
      }
      /* One in a header is found in every file that includes it. */
      if (!rc && out.len && !ccoup_has_line(reason, out.data)) {
        rc = ccoup_buf_str(reason, out.data);
      }
      is_refused |= !is_unchecked;
      free(out.data);
    }
    for (const char *s = !found && c.names.len ? c.names.data : "", *end; !rc && *s; s = end + 1) {
      end = strchr(s, '\n');
      struct ccoup_buf out = {0};
      sscanf(s, "line %d: ", &line);
      const char *marker = ccoup_marker_at(NULL, 0, unmanaged, n_unmanaged, path, line);
      if (marker) {
        rc = ccoup_buf_printf(&out, "error %s: %.*s\n", marker, (int)(end - s), s);
      }
      if (!rc && marker && !ccoup_has_line(errors, out.data)) {
        rc = ccoup_buf_str(errors, out.data);
      }
      free(out.data);
    }
  }
  ccoup_end_check(&c);
  return rc ? rc : is_refused ? -EINVAL : 0;
}
