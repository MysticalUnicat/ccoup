// ccoup
#pragma once
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_check_code.h"
#include "function_ccoup_file_text.h"
#include "function_ccoup_has_line.h"
#include "function_ccoup_message_place.h"
/* Get the text of a file in /query/errors: the messages of the parser about a file of the
 * project as it is, or if there are none, the names in it that nothing declares. */
static int ccoup_read_errors(const char *path, struct ccoup_buf *out) {
  struct ccoup_check c = {0};
  char file[PATH_MAX], *text = NULL;
  int line = 0, column = 0;
  pthread_mutex_lock(&ccoup_query_lock);
  int rc = ccoup_file_text(&text, path);
  /* Not whether there are messages, as some are no errors. */
  int found = rc ? rc : ccoup_check_code(&c, path, text);
  rc = found < 0 ? found : 0;
  for (char *s = found == 1 && c.messages.len ? c.messages.data : NULL, *next; !rc && s; s = next) {
    next = strchr(s, '\n');
    if (next) {
      *next++ = '\0'; /* a place is only looked for in the line itself */
    }
    const char *message = ccoup_message_place(file, &line, &column, &c, s);
    if (*file) {
      rc = ccoup_buf_printf(out, "%s:%d:%d: %s\n", file, line, column, message);
    } else if (*s) {
      rc = ccoup_buf_printf(out, "%s: %s\n", path, message);
    }
  }
  for (const char *s = !found && c.names.len ? c.names.data : "", *end; !rc && *s; s = end + 1) {
    int start = 0;
    struct ccoup_buf line_out = {0};
    end = strchr(s, '\n');
    sscanf(s, "line %d: %n", &line, &start);
    rc = ccoup_buf_printf(&line_out, "%s:%d: %.*s\n", path, line, (int)(end - s) - start, s + start);
    if (!rc && !ccoup_has_line(out, line_out.data)) {
      rc = ccoup_buf_str(out, line_out.data);
    }
    free(line_out.data);
  }
  pthread_mutex_unlock(&ccoup_query_lock);
  free(text);
  free(c.names.data);
  free(c.messages.data);
  return rc;
}
