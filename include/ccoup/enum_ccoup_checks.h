// ccoup
#pragma once
/* Which errors can be told after a save of unmanaged code: those of a kind that its file
 * did not have before. */
enum ccoup_checks {
  CCOUP_CHECK_UNKNOWN, /* not found out yet */
  CCOUP_CHECK_NOTHING,
  CCOUP_CHECK_SYNTAX,
  CCOUP_CHECK_NAMES, /* also names that nothing declares */
};
