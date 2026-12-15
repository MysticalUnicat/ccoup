// ccoup
#pragma once
#include "ccoup/typedef_ccoup_parsed_decl_fn.h"
/* Like a quiet ccoup_parse_file(). Safe to call from several threads, but fn must
 * not call back into the cache. `project` must be the same on every call. */
int ccoup_cached_decls(const char *project, const char *file, ccoup_parsed_decl_fn *fn,
                       void *arg);
