// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
/* Make lines first to last (from 1) of text empty. */
static void ccoup_blank_lines(char *text, int first, int last) {
  for (int line = 1; *text && line <= last; line++) {
    size_t n = strcspn(text, "\n");
    if (line >= first) {
      memset(text, ' ', n);
    }
    text += n + (text[n] == '\n');
  }
}
