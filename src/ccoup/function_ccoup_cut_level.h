// ccoup
#pragma once
#include <ctype.h>
#include <limits.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_level_names.h"
#include "function_ccoup_read_marker.h"
/* Cut the level off the end of a marker in a saved view, and return it. The marker of a
 * managed block is first read as it is, as signature and marker can be names too; that of an
 * unmanaged one ends in a line number, so what follows that is a level. */
static enum ccoup_level ccoup_cut_level(char *marker) {
  char module[NAME_MAX + 1], type[16], name[NAME_MAX + 1];
  char *space = strrchr(marker, ' ');
  int level = CCOUP_SIGNATURE;
  while (space && ccoup_level_names[level] && strcmp(space + 1, ccoup_level_names[level]) != 0) {
    level++;
  }
  if (!space || !ccoup_level_names[level]) {
    return CCOUP_FULL;
  }
  if (strncmp(marker, "unmanaged ", 10) == 0) {
    if (!isdigit((unsigned char)space[-1])) {
      return CCOUP_FULL;
    }
    *space = '\0';
    return (enum ccoup_level)level;
  }
  if (ccoup_read_marker(marker, module, type, name)) {
    return CCOUP_FULL;
  }
  *space = '\0';
  if (!ccoup_read_marker(marker, module, type, name)) {
    *space = ' ';
    return CCOUP_FULL;
  }
  return (enum ccoup_level)level;
}
