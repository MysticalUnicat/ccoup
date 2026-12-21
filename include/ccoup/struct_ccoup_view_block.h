// ccoup
#pragma once
#include "ccoup/enum_ccoup_level.h"
/* One declaration in a view. */
struct ccoup_view_block {
  char *marker; /* its "// ccoup" line, without that */
  char *text;   /* as last read or saved; all of it, also where less is shown */
  /* Where it is now; a save can move it while the marker stays the same. */
  char *type, *name; /* name is NULL if unmanaged */
  char *path;
  int first, last; /* lines, if unmanaged */
  int is_target;   /* a depends_on view is about it: leaving it out removes it */
  /* How much of it the view shows. A save leaves it as it is if that is not all of it. */
  enum ccoup_level level;
  int key;     /* the setting that gave it that level, as in ccoup_setting_keys */
  char *shown; /* its text in the view, if not full */
  /* What its files were before it was removed, in case it comes back. */
  char *removed, *removed_header;
};
