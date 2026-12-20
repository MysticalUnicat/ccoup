// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include "ccoup/global_ccoup_project_path.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
/* Add the file name of the view of each module, as in /src and /query/module. */
static void ccoup_list_module_views(char ***v, size_t *n, size_t *cap) {
  char name[NAME_MAX + 1], **modules = NULL;
  size_t n_modules = 0, cap_modules = 0;
  ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap_modules);
  for (size_t i = 0; i < n_modules; i++) {
    snprintf(name, sizeof name, "%.253s.c", modules[i]);
    ccoup_add_string(v, n, cap, name);
  }
  ccoup_free_strings(modules, n_modules);
}
