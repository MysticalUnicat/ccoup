// ccoup
#pragma once
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/struct_ccoup_settings.h"
/* The level of targets (key 0), users (1) or uses (2): their own, else that of detail for
 * the last two, else full. */
static enum ccoup_level ccoup_setting_level(const struct ccoup_settings *settings, int key) {
  if (settings->given & (1u << key)) {
    return settings->levels[key];
  }
  return key > 0 && (settings->given & (1u << 3)) ? settings->levels[3] : CCOUP_FULL;
}
