// ccoup
#pragma once
#include <ftw.h>
#include <stdio.h>
#include <sys/stat.h>
/* For nftw(). */
static int ccoup_remove_one(const char *path, const struct stat *st, int type,
                            struct FTW *where)
{
    (void)st; (void)type; (void)where;
    return remove(path);
}
