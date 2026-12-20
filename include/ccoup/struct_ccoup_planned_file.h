// ccoup
#pragma once
#include <sys/types.h>
#include "ccoup/struct_ccoup_change.h"
/* Where a file is that a save is going to change, whatever path leads to it. */
struct ccoup_planned_file {
  const struct ccoup_change *change;
  dev_t dev; /* of the nearest directory that there is already */
  ino_t ino;
  const char *rest; /* the path from there */
};
