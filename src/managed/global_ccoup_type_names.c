// ccoup
#include "ccoup/global_ccoup_type_names.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
const char *const ccoup_type_names[] = {
    [C2MIR_DECL_STRUCT] = "struct",   [C2MIR_DECL_UNION] = "union",
    [C2MIR_DECL_ENUM] = "enum",       [C2MIR_DECL_TYPEDEF] = "typedef",
    [C2MIR_DECL_GLOBAL] = "global",   [C2MIR_DECL_FUNCTION] = "function",
    [C2MIR_DECL_ENUMERATOR] = "enumerator",
};
