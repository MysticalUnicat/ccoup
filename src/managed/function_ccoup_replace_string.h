// ccoup
#pragma once
#include <errno.h>
#include <stdlib.h>
#include <string.h>
static int ccoup_replace_string(char **s, const char *with)
{
    char *copy = strdup(with);
    if (!copy)
        return -ENOMEM;
    free(*s);
    *s = copy;
    return 0;
}
