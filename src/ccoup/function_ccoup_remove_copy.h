// ccoup
#pragma once
#include <ftw.h>
#include "function_ccoup_remove_one.h"
/* Remove what ccoup_make_copy() made. */
static void ccoup_remove_copy(const char *dir) {
  nftw(dir, ccoup_remove_one, 16, FTW_DEPTH | FTW_PHYS);
}
