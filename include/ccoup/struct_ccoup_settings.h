// ccoup
#pragma once
#include "ccoup/enum_ccoup_level.h"
/* What is set for a view, by key as in ccoup_setting_keys: targets, users, uses and detail.
 * ccoup_setting_level() tells what that comes to. */
struct ccoup_settings {
  enum ccoup_level levels[4];
  unsigned given; /* a bit for each key that has a level */
};
