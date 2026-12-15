// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stdio.h>
/* Make a file in dir that is not there yet, with each '~' in text replaced. */
static int ccoup_write_new(const char *dir, const char *path, const char *text,
                           const char *with)
{
    char full[PATH_MAX];
    if (snprintf(full, sizeof full, "%s/%s", dir, path) >= PATH_MAX)
        return -ENAMETOOLONG;
    FILE *f = fopen(full, "wx");
    if (!f)
        return -errno;
    for (const char *s = text; *s; s++)
        if (*s == '~')
            fputs(with, f);
        else
            putc(*s, f);
    int rc = ferror(f) ? -EIO : 0;
    return fclose(f) != 0 && !rc ? -errno : rc;
}
