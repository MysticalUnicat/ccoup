// ccoup
#pragma once
#include <stddef.h>
/* A reason why declarations cannot be promoted, as it is told. */
struct ccoup_cause {
  char *text;
  size_t n_blocked, order;
};
