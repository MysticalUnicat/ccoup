// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_level_names.h"
#include "ccoup/global_ccoup_setting_keys.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_printf.h"
/* Add a setting, "<key>=<level>" in the first len bytes of s, as it is given in a path, an
 * option or the first line of a view. Returns -EINVAL for a key or level that does not
 * exist, or a key that is given already, and says why in reason if that is not NULL. */
static int ccoup_read_setting(struct ccoup_settings *settings, const char *s, size_t len, struct ccoup_buf *reason) {
  const char *eq = memchr(s, '=', len);
  size_t n = eq ? (size_t)(eq - s) : len;
  int key = 0, level = 0;
  while (ccoup_setting_keys[key] && (strlen(ccoup_setting_keys[key]) != n || memcmp(s, ccoup_setting_keys[key], n))) {
    key++;
  }
  if (!eq || !ccoup_setting_keys[key]) {
    if (reason) {
      ccoup_buf_printf(reason, "there is no setting \"%.*s\"\n", (int)n, s);
    }
    return -EINVAL;
  }
  const char *value = eq + 1;
  size_t value_len = len - n - 1;
  while (ccoup_level_names[level] &&
         (strlen(ccoup_level_names[level]) != value_len || memcmp(value, ccoup_level_names[level], value_len))) {
    level++;
  }
  if (!ccoup_level_names[level]) {
    if (reason) {
      ccoup_buf_printf(reason, "the setting \"%s\" has no level \"%.*s\", only full, signature or marker\n",
                       ccoup_setting_keys[key], (int)value_len, value);
    }
    return -EINVAL;
  }
  if (settings->given & (1u << key)) {
    if (reason) {
      ccoup_buf_printf(reason, "the setting \"%s\" is given twice\n", ccoup_setting_keys[key]);
    }
    return -EINVAL;
  }
  settings->given |= 1u << key;
  settings->levels[key] = (enum ccoup_level)level;
  return 0;
}
