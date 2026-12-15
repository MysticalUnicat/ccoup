// ccoup
#pragma once
#include <limits.h>
struct decl {
    char path[PATH_MAX]; /* relative to project root */
    int ns;              /* index into namespaces */
    int where;           /* 0 include/, 1 src/managed *.h, 2 src/managed *.c */
};
