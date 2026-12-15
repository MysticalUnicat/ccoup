// ccoup
#include <fuse3/fuse.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_fuse_ops.h"
#include "ccoup/global_n_project_defines.h"
#include "ccoup/global_project_defines.h"
#include "function_cmd_decls.h"
#include "function_cmd_deps.h"
#include "function_cmd_includes.h"
#include "function_cmd_promote.h"
#include "function_new_project.h"
#include "function_open_project.h"
/* Ccoup, piece 1: a FUSE view of a "naked" Ccoup project.
 *
 *   ccoup <project-dir> <mountpoint> [-D...] [fuse options]
 *   ccoup new <project-dir> <mountpoint> [-D...] [fuse options]
 *                                      make an empty project and mount it
 *   ccoup decls <project-dir> <file> [-D...]   list the declarations in a file
 *   ccoup deps <project-dir> <file> [-D...]    list what a file uses
 *   ccoup includes <project-dir> <file> [-D...]
 *                                      work out a file's #include lines
 *   ccoup promote <project-dir> [<type> <name>] [-D...]
 *                                      make an unmanaged declaration managed, or
 *                                      list those that can be
 *
 * Every real file and directory of the project is passed through as is.
 * Added on top are views of many declarations, which can be saved:
 *
 *   /query/prefix/<prefix>.c     those whose name starts with <prefix>
 *   /query/with_dep/<name>.c     those with that name, and what they use
 *   /query/depends_on/<name>.c   those with that name, and what uses them
 *   /query/related_to/<name>.c   all of those
 *   /src/managed.c               everything managed
 *   /query/failed/<id>/          what could not be saved, and why
 *
 * A declaration lives in a file named <namespace>_<name>.<ext>, where the
 * namespace is struct, enum, function, global or typedef. Declarations are
 * found in include/<project_name>/ and src/managed/. Their file names are
 * trusted; files under src/unmanaged/ are parsed to find what they define.
 */
int main(int argc, char *argv[])
{
    int is_new = argc > 1 && strcmp(argv[1], "new") == 0;
    if (is_new) { /* the rest is the same */
        argv[1] = argv[0];
        argv++;
        argc--;
    }
    int (*cmd)(const char *, const char *, char **, size_t) =
        argc < 2 || is_new               ? NULL
        : !strcmp(argv[1], "decls")    ? cmd_decls
        : !strcmp(argv[1], "deps")     ? cmd_deps
        : !strcmp(argv[1], "includes") ? cmd_includes
                                         : NULL;
    int is_promote = !is_new && argc > 1 && strcmp(argv[1], "promote") == 0;
    int has_name = is_promote && argc > 3 && argv[3][0] != '-';
    int n = is_promote ? (has_name ? 5 : 3) : cmd ? 4 : 3, bad = argc < n;
    project_defines = calloc((size_t)argc + 1, sizeof *project_defines);
    if (!project_defines)
        return 1;
    for (int i = n; i < argc; i++)
        if (strncmp(argv[i], "-D", 2) == 0 && argv[i][2])
            project_defines[n_project_defines++] = argv[i] + 2;
        else if (cmd || is_promote)
            bad = 1;
        else
            argv[n++] = argv[i]; /* for FUSE */
    if (!cmd && !is_promote && !bad)
        argv[argc = n] = NULL;
    if (bad) {
        fprintf(stderr,
                "usage: %s [new] <project-dir> <mountpoint> [-D<name>[=<value>]...] "
                "[fuse options]\n"
                "       %s decls|deps|includes <project-dir> <file> "
                "[-D<name>[=<value>]...]\n"
                "       %s promote <project-dir> [<type> <name>] "
                "[-D<name>[=<value>]...]\n",
                argv[0], argv[0], argv[0]);
        return 2;
    }
    if (cmd)
        return cmd(argv[2], argv[3], project_defines, n_project_defines);
    if (is_promote)
        return !open_project(argv[2]) ||
               cmd_promote(has_name ? argv[3] : NULL, has_name ? argv[4] : NULL);
    if (is_new && new_project(argv[1], argv[2]) != 0)
        return 1;
    if (!open_project(argv[1]))
        return 1;
    /* Drop the project dir from argv; the rest goes to FUSE. */
    argv[1] = argv[0];
    return fuse_main(argc - 1, argv + 1, &fuse_ops, NULL);
}
