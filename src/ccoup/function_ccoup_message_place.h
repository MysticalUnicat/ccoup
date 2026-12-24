// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_planned_change.h"
#include "function_ccoup_show_file.h"
/* Get the file and the line that a message of the parser is about, and return where its
 * text starts. file is empty if the message has no place. */
static const char *ccoup_message_place(char file[PATH_MAX], int *line, const struct ccoup_check *c,
                                       const char *message) {
  file[0] = '\0';
  for (const char *s = message; (s = strchr(s, ':')); s++) {
    int column, end = 0;
    if (sscanf(s, ":%d:%d: %n", line, &column, &end) == 2 && end) {
      char path[PATH_MAX];
      snprintf(path, sizeof path, "%.*s", (int)(s - message), message);
      const struct ccoup_change *change = ccoup_planned_change(c, path);
      if (change && change->path) {
        snprintf(file, PATH_MAX, "%s", change->path);
      } else {
        ccoup_show_file(file, path);
      }
      return s + end;
    }
  }
  return message;
}
