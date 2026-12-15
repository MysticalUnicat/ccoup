// ccoup
#include "ccoup/global_name_types.h"
#include <stddef.h>
#include "ccoup/struct_name_type.h"
const struct name_type name_types[] = {
    {"call", {"function", "global"}},
    {"name", {"global", "function", "enumerator"}},
    {"typedef", {"typedef"}},
    {"struct", {"struct"}},
    {"union", {"union"}},
    {"enum", {"enum"}},
    {"macro", {NULL}}, /* only system headers have macros that are looked up */
    {NULL, {NULL}},
};
