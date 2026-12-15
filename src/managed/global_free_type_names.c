// ccoup
#include "ccoup/global_free_type_names.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
const char *const free_type_names[] = {
    [C2MIR_FREE_CALL] = "call",       [C2MIR_FREE_NAME] = "name",
    [C2MIR_FREE_TYPEDEF] = "typedef", [C2MIR_FREE_STRUCT] = "struct",
    [C2MIR_FREE_UNION] = "union",     [C2MIR_FREE_ENUM] = "enum",
};
