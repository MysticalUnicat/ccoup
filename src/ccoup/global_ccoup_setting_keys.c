// ccoup
#include "ccoup/global_ccoup_setting_keys.h"
#include <stddef.h>
/* The settings of a view, in the order they are printed in. Each has a level, as in
 * ccoup_level_names. */
const char *const ccoup_setting_keys[] = {
  "targets", /* what a view is about; everything in prefix, module and src */
  "users",   /* what uses a target */
  "uses",    /* what a target uses */
  "detail",  /* users and uses, unless they are given themselves; never printed */
  NULL,
};
