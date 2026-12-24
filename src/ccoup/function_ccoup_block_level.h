// ccoup
#pragma once
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_setting_level.h"
/* The level of a block with roles, a bit for each key of ccoup_setting_keys that is one:
 * the most detailed of them. key gets the one that gives it. Without a role, it is full. */
static enum ccoup_level ccoup_block_level(const struct ccoup_settings *settings, unsigned roles, int *key) {
  enum ccoup_level level = CCOUP_MARKER;
  *key = -1;
  for (int k = 0; k < 3; k++) {
    if ((roles & (1u << k)) && (*key < 0 || ccoup_setting_level(settings, k) < level)) {
      level = ccoup_setting_level(settings, k);
      *key = k;
    }
  }
  if (*key < 0) {
    *key = 0;
    level = CCOUP_FULL;
  }
  return level;
}
