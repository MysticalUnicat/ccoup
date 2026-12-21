// ccoup
#pragma once
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_level_names.h"
#include "ccoup/global_ccoup_setting_keys.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_setting_level.h"
/* Append the settings that are not the default, in key order and with detail replaced by
 * what it stands for, each between before and after: "; <key>=<level>" in the first line of
 * a view, "<key>=<level>/" in its path. Appends nothing for a view without settings. */
static int ccoup_print_settings(struct ccoup_buf *out, const struct ccoup_settings *settings, const char *before,
                                const char *after) {
  int rc = 0;
  for (int key = 0; !rc && key < 3; key++) {
    enum ccoup_level level = ccoup_setting_level(settings, key);
    if (level != CCOUP_FULL) {
      rc = ccoup_buf_printf(out, "%s%s=%s%s", before, ccoup_setting_keys[key], ccoup_level_names[level], after);
    }
  }
  return rc;
}
