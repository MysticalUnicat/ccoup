// ccoup
#pragma once
#include "ccoup/enum_ccoup_checks.h"
/* One declaration in a view. */
struct ccoup_view_block {
  char *marker; /* its "// ccoup" line, without that */
  char *text;   /* as last read or saved */
  /* Where it is now; a save can move it while the marker stays the same. */
  char *type, *name; /* name is NULL if unmanaged */
  char *path;
  int first, last;          /* lines, if unmanaged */
  enum ccoup_checks checks; /* of its file, if unmanaged */
  int is_target;            /* a depends_on view is about it: leaving it out removes it */
  /* What its files were before it was removed, in case it comes back. */
  char *removed, *removed_header;
};
