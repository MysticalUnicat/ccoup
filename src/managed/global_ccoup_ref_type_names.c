// ccoup
#include "ccoup/global_ccoup_ref_type_names.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
const char *const ccoup_ref_type_names[] = {
    [C2MIR_REF_STRUCT] = "struct",     [C2MIR_REF_UNION] = "union",
    [C2MIR_REF_ENUM] = "enum",         [C2MIR_REF_ENUMERATOR] = "enum",
    [C2MIR_REF_TYPEDEF] = "typedef",   [C2MIR_REF_GLOBAL] = "global",
    [C2MIR_REF_FUNCTION] = "function", [C2MIR_REF_MACRO] = "macro",
    [C2MIR_REF_UNKNOWN] = "unknown",
};
