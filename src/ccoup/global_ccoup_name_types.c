// ccoup
#include "ccoup/global_ccoup_name_types.h"
#include <stddef.h>
#include "ccoup/struct_ccoup_name_type.h"
const struct ccoup_name_type ccoup_name_types[] = {
  {"call",    {"function", "global"}              },
  {"name",    {"global", "function", "enumerator"}},
  {"typedef", {"typedef"}                         },
  {"struct",  {"struct"}                          },
  {"union",   {"union"}                           },
  {"enum",    {"enum"}                            },
  {"macro",   {NULL}                              }, /* only system headers have macros that are looked up */
  {NULL,      {NULL}                              },
};
