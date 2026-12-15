// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "function_ccoup_skip_dir.h"
/* Make a path that starts with ccoup_project_path relative to the project, without
 * any "..". Returns 0 if the file is outside of it. Only looks at the text,
 * since the project may be below the mount. */
static int ccoup_project_file(char *out, size_t size, const char *path)
{
    const char *s = ccoup_skip_dir(path, ccoup_project_path);
    size_t n = 0;
    while (s && *s) {
        size_t len = strcspn(s, "/");
        if (len == 2 && strncmp(s, "..", 2) == 0) {
            if (n == 0)
                return 0;
            while (n && out[--n] != '/')
                ;
        } else if (len && !(len == 1 && *s == '.')) {
            if (n + len + 2 > size)
                return 0;
            if (n)
                out[n++] = '/';
            memcpy(out + n, s, len);
            n += len;
        }
        s += len + (s[len] == '/');
    }
    out[n] = '\0';
    return n > 0;
}
