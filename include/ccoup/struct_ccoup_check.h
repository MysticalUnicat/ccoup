// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_planned_file.h"
/* For checking files as they are, or as they will be after a save. */
struct ccoup_check {
  struct ccoup_planned_file *files;
  size_t n_files;
  struct ccoup_buf names;    /* "line <n>: nothing declares <name>" lines */
  struct ccoup_buf messages; /* of the parser, as they are */
};
