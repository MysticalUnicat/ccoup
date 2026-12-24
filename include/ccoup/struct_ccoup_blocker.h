// ccoup
#pragma once
#include <stddef.h>
/* What keeps a node of a graph from being promoted. Others are given by their index there. */
struct ccoup_blocker {
  int is_blocked; /* the rest is empty if not */
  char *why;      /* NULL if it only waits for others */
  size_t *waits;  /* what has to be promoted first */
  size_t n_waits, cap_waits;
  size_t *users; /* what waits for this */
  size_t n_users, cap_users;
  int is_told;
};
