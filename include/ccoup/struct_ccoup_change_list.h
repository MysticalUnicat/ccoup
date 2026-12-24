// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_change.h"
/* Everything a save is going to do, worked out before any file is touched. */
struct ccoup_change_list {
  struct ccoup_change *v;
  size_t n, cap;
  /* What it is planned on top of: files that are not in v are as they are there. NULL for
   * the files as they are now. Not freed with it. */
  const struct ccoup_change_list *base;
};
