// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
/* Whether a new project can have a name, which is used for the directory of its
 * headers, and for the executable in its Makefile. */
static int ccoup_is_project_name(const char *name)
{
    static const char *const taken[] = {"include", "src", "query", "clean", "Makefile"};
    for (size_t i = 0; i < sizeof taken / sizeof *taken; i++)
        if (strcmp(name, taken[i]) == 0)
            return 0;
    return (isalnum((unsigned char)*name) || *name == '_') &&
           name[strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                             "0123456789_.+-")] == '\0';
}
