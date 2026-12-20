// ccoup
#pragma once
#include <limits.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
/* What ccoup_check_code() finds out about an unmanaged file that a save changes. */
struct ccoup_check {
  const struct ccoup_change_list *plan; /* of the save */
  const char *root;                     /* the real path of the project */
  struct ccoup_buf names;               /* "line <n>: nothing declares <name>" lines */
  struct ccoup_buf messages;            /* of the parser, as they are */
  char taken[PATH_MAX];                 /* a header that it needs and the save deletes, or empty */
};
