// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/typedef_ccoup_file_text_fn.h"
#include "ccoup/typedef_ccoup_free_name_fn.h"
#include "ccoup/typedef_ccoup_is_typedef_fn.h"
#include "ccoup/typedef_ccoup_parsed_decl_fn.h"
#include "ccoup/typedef_ccoup_parsed_dep_fn.h"
#include "ccoup/typedef_ccoup_parsed_ref_fn.h"
/* What ccoup_parse_file() does besides parsing. Callbacks may be NULL. */
struct ccoup_parse_options {
  ccoup_parsed_decl_fn *decl;    /* for each declaration in the file itself */
  ccoup_parsed_ref_fn *ref;      /* for each use in the file itself; checks types too */
  int ref_everywhere;            /* also for uses in included files */
  ccoup_free_name_fn *free_name; /* for each name used but not declared in the file */
  ccoup_is_typedef_fn *is_typedef;
  ccoup_parsed_dep_fn *dep;      /* for each file read */
  ccoup_file_text_fn *file_text; /* for texts of included files that are not in them yet */
  void *arg;                     /* for the callbacks */
  struct ccoup_buf *errors;      /* append errors here and not to stderr, if not NULL */
  int quiet;                     /* do not print errors to stderr */
  char **defines;                /* NAME or NAME=VALUE, like the compiler's -D */
  size_t n_defines;
  const char *text; /* to parse in place of the file's own, if not NULL */
};
