// ccoup
#pragma once
#include <stddef.h>
#include <time.h>
#include "ccoup/struct_ccoup_dep.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "ccoup/struct_ccoup_use.h"
struct ccoup_entry {
  struct ccoup_entry *next;
  char *file;
  struct ccoup_parsed_decl *decls;
  size_t n_decls, cap_decls;
  struct ccoup_use *uses; /* only in ccoup_use_cache */
  size_t n_uses, cap_uses;
  struct ccoup_include_list *names; /* to look up names in, while parsing */
  struct ccoup_dep *deps;
  size_t n_deps, cap_deps;
  int result; /* of ccoup_parse_file */
  int out_of_memory;
  int is_loaded; /* from the database */
  struct timespec parsed;
};
