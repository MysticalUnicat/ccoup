/* parse_file() results, kept until the file or anything it includes changes. */
#ifndef CCOUP_DECL_CACHE_H
#define CCOUP_DECL_CACHE_H

#include "parse.h"

/* Like a quiet parse_file(). Safe to call from several threads, but fn must
 * not call back into the cache. `project` must be the same on every call. */
int cached_decls(const char *project, const char *file, parsed_decl_fn *fn,
                 void *arg);

#endif
