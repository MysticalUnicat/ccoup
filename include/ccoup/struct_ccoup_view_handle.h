// ccoup
#pragma once
#include "ccoup/struct_ccoup_buf.h"
/* An open file in the mount. */
struct ccoup_view_handle {
  int fd; /* of a real file, or -1 for what Ccoup makes up: */
  struct ccoup_buf b;
  int is_writable;
  int is_dirty;  /* written to since it was last saved */
  int rc;        /* of the last save */
  char check[9]; /* the view that is checked instead of saved, in /query/check, or empty */
};
