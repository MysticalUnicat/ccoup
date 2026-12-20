// ccoup
#pragma once
#include <limits.h>
#include "ccoup/struct_ccoup_buf.h"
/* For checking unmanaged files as they will be after a save. That is done in a directory that
 * stands for "/", so that every relative path and link leads to the same place as it does in
 * the project, also if it leaves that. It only gets the directories that something is read
 * from, see ccoup_reach(); all else is a link to the original. */
struct ccoup_check {
  char base[PATH_MAX];       /* that directory */
  char root[PATH_MAX];       /* the project, as a real path */
  struct ccoup_buf names;    /* "line <n>: nothing declares <name>" lines */
  struct ccoup_buf messages; /* of the parser, as they are */
  int rc;
};
