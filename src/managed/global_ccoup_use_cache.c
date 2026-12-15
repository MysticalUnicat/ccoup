// ccoup
#include "ccoup/global_ccoup_use_cache.h"
#include "ccoup/struct_ccoup_entry.h"
/* Like ccoup_decl_cache, for what files use. Needs ccoup_query_lock. */
struct ccoup_entry *ccoup_use_cache;
