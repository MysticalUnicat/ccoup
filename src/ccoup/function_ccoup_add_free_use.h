// ccoup
#pragma once
#include <stddef.h>
#include "function_ccoup_add_use.h"
/* Note a name that a managed file does not declare. */
static void ccoup_add_free_use(void *arg, const char *use, const char *name)
{
    ccoup_add_use(arg, use, name, NULL, 0);
}
