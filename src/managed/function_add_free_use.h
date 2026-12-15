// ccoup
#pragma once
#include <stddef.h>
#include "function_add_use.h"
/* Note a name that a managed file does not declare. */
static void add_free_use(void *arg, const char *use, const char *name)
{
    add_use(arg, use, name, NULL, 0);
}
