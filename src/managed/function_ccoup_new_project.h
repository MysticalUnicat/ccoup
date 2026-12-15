// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "function_ccoup_is_project_name.h"
#include "function_ccoup_make_dir.h"
#include "function_ccoup_write_new.h"
/* Make a project that does nothing yet, in a directory that is new or empty,
 * and the directory to mount it on. Prints what went wrong. */
static int ccoup_new_project(const char *dir, const char *mountpoint)
{
    static const char makefile[] =
        "# Compiles every .c in src/managed/ and src/unmanaged/ into one executable.\n"
        "SRCS := $(wildcard src/managed/*.c src/unmanaged/*.c)\n"
        "HDRS := $(wildcard include/*/*.h src/managed/*.h src/unmanaged/*.h)\n"
        "CFLAGS ?= -O2 -g -Wall\n"
        "\n"
        "@: $(SRCS) $(HDRS) Makefile\n"
        "\t$(CC) $(CFLAGS) -Iinclude -Isrc/managed -o @ $(SRCS)\n"
        "\n"
        "clean:\n"
        "\trm -f @\n"
        "\n"
        ".PHONY: clean\n";
    static const char main_c[] = "// ccoup\nint main(void)\n{\n    return 0;\n}\n";
    char real[PATH_MAX], path[PATH_MAX], name[NAME_MAX + 1];
    const char *what = dir;
    /* Find the name before making anything. "." and the like have to exist. */
    int rc;
    if (!realpath(dir, real)) {
        snprintf(real, sizeof real, "/%s", dir);
        for (size_t n = strlen(real); n > 1 && real[n - 1] == '/';)
            real[--n] = '\0';
    }
    snprintf(name, sizeof name, "%s", strrchr(real, '/') + 1);
    if (!ccoup_is_project_name(name)) {
        fprintf(stderr, "%s: \"%s\" cannot be the name of a project\n", dir, name);
        return -EINVAL;
    }
    rc = ccoup_make_dir(dir, 1);
    if (!rc && !realpath(dir, real))
        rc = -errno;
    const char *const dirs[][2] = {
        {"include", ""}, {"include/", name},
        {"src", ""}, {"src/managed", ""}, {"src/unmanaged", ""},
    };
    for (size_t i = 0; !rc && i < sizeof dirs / sizeof *dirs; i++)
        rc = snprintf(path, sizeof path, "%s/%s%s", real, dirs[i][0], dirs[i][1]) <
                     PATH_MAX
                 ? ccoup_make_dir(path, 0) : -ENAMETOOLONG;
    if (!rc)
        rc = ccoup_write_new(real, "src/managed/function_main.c", main_c, name);
    if (!rc)
        rc = ccoup_write_new(real, "Makefile", makefile, name);
    if (!rc)
        rc = ccoup_write_new(real, ".gitignore", "/@\n", name);
    if (!rc) {
        what = mountpoint;
        rc = ccoup_make_dir(mountpoint, 0);
    }
    if (rc)
        fprintf(stderr, "%s: %s\n", what, strerror(-rc));
    return rc;
}
