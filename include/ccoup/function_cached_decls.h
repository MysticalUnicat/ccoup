// ccoup
#pragma once
#include "ccoup/typedef_parsed_decl_fn.h"
/* Like a quiet parse_file(). Safe to call from several threads, but fn must
 * not call back into the cache. `project` must be the same on every call. */
int cached_decls(const char *project, const char *file, parsed_decl_fn *fn,
                 void *arg);
