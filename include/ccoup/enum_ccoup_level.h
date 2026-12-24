// ccoup
#pragma once
/* How much of a declaration a view shows, from the most to the least. */
enum ccoup_level {
  CCOUP_FULL,      /* all of it */
  CCOUP_SIGNATURE, /* the comment above it, and its signature */
  CCOUP_MARKER,    /* only its "// ccoup" line */
};
