// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_read_setting.h"
/* Read the first line of a saved view: "// ccoup view <id>: <query>; <setting>... (". Settings
 * that do not exist are left out; if reason is not NULL, it says which. */
static int ccoup_read_view_id(const struct ccoup_buf *text, char id[9], char query[NAME_MAX + 1],
                              struct ccoup_settings *settings, struct ccoup_buf *reason) {
  const char *line = text->data;
  int start = 0;
  *settings = (struct ccoup_settings){0};
  query[0] = '\0';
  if (sscanf(line, "// ccoup view %8[0-9a-f]: %n", id, &start) != 1 || !start) {
    return 0;
  }
  const char *s = line + start, *end = s + strcspn(s, "\n");
  const char *paren = memmem(s, (size_t)(end - s), " (", 2);
  end = paren ? paren : end;
  const char *semi = memmem(s, (size_t)(end - s), "; ", 2);
  size_t n = (size_t)((semi ? semi : end) - s);
  if (n > NAME_MAX) {
    return 0;
  }
  snprintf(query, NAME_MAX + 1, "%.*s", (int)n, s);
  for (s = semi; s && s < end; s = semi) {
    s += 2;
    semi = memmem(s, (size_t)(end - s), "; ", 2);
    size_t len = (size_t)((semi ? semi : end) - s);
    struct ccoup_buf why = {0};
    if (ccoup_read_setting(settings, s, len, reason ? &why : NULL) && reason) {
      ccoup_buf_printf(reason, "in the first line, %s", why.data ? why.data : "a setting is wrong\n");
    }
    free(why.data);
  }
  return *query != '\0';
}
