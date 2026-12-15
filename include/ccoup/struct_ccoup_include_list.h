// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_symbol.h"
/* The #include lines a file needs, and what is needed to work them out. */
struct ccoup_include_list {
  const char *project;
  const struct ccoup_change_list *plan; /* files about to change, or NULL */
  char module[NAME_MAX + 1];            /* that the file is in, empty if none */
  int in_src;                           /* whether it is in src/, not in include/ */
  char **v;                             /* what to write after #include, with quotes or <> */
  size_t n, cap;
  char **unknown; /* names nothing declares */
  size_t n_unknown, cap_unknown;
  struct ccoup_symbol *symbols; /* filled when first needed: */
  size_t n_symbols, cap_symbols;
  int has_enums;              /* constants of managed enums are in symbols */
  int has_unmanaged;          /* declarations in src/unmanaged are, too */
  const char *include;        /* of the header being added to symbols */
  struct ccoup_symbol *decls; /* what the file itself declares */
  size_t n_decls, cap_decls;
  struct ccoup_buf *errors; /* where to put errors in the code; NULL for stderr */
  int rc;
};
