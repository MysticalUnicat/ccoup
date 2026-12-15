// ccoup
#include "ccoup/global_use_cache.h"
#include "ccoup/struct_entry.h"
/* Like decl_cache, for what files use. Needs query_lock. */
struct entry *use_cache;
