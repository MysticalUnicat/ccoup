// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view_block.h"
/* The marker of the edit that a line of a file will be in, or NULL. Those of unmanaged code
 * are sorted by file, then from the last line to the first. */
static const char *ccoup_marker_at(const struct ccoup_edit *managed, size_t n_managed,
                                   const struct ccoup_edit *unmanaged, size_t n_unmanaged, const char *path, int line) {
  for (size_t i = 0; i < n_managed; i++) {
    if (strcmp(managed[i].path, path) == 0) {
      return managed[i].marker;
    }
  }
  int by = 0; /* how far the code before it moves this */
  for (size_t i = n_unmanaged; i-- > 0;) {
    const struct ccoup_view_block *b = unmanaged[i].old;
    if (strcmp(b->path, path) != 0) {
      continue;
    }
    int lines = 0;
    for (const char *s = unmanaged[i].text; (s = strchr(s, '\n')); s++) {
      lines++;
    }
    if (b->first + by <= line && line < b->first + by + lines) {
      return unmanaged[i].marker;
    }
    by += lines - (b->last - b->first + 1);
  }
  return NULL;
}
