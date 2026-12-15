// ccoup
#include "ccoup/global_ccoup_query_types.h"
#include <stddef.h>
/* Directories in /query that have a view for every name. */
const char *const ccoup_query_types[] = {
    "prefix",     /* names that start with it, ignoring case */
    "with_dep",   /* declarations with that name, and what they use */
    "depends_on", /* declarations with that name, and what uses them */
    "related_to", /* all of those */
    NULL,
};
