// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "function_ccoup_show_path.h"
/* Get the file and the line that a message of the parser is about, and return where its
 * text starts. file becomes relative to the project, also if the message is about the copy
 * of it in the directory copy. It is empty if the message has no place. */
static const char *ccoup_message_place(char file[PATH_MAX], int *line, const char *message, const char *copy,
                                       const char *root) {
  file[0] = '\0';
  for (const char *s = message; (s = strchr(s, ':')); s++) {
    int column, end = 0;
    if (sscanf(s, ":%d:%d: %n", line, &column, &end) == 2 && end) {
      char path[PATH_MAX];
      snprintf(path, sizeof path, "%.*s", (int)(s - message), message);
      ccoup_show_path(file, PATH_MAX, copy, path);
      if (*file == '/') {
        ccoup_show_path(file, PATH_MAX, root, path);
      }
      return s + end;
    }
  }
  return message;
}
