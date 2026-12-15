// ccoup
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_fuse_ops.h"
#include "ccoup/global_root_fd.h"
#include "function_cmd_decls.h"
#include "function_cmd_deps.h"
#include "function_cmd_includes.h"
/* Ccoup, piece 1: a FUSE view of a "naked" Ccoup project.
 *
 *   ccoup <project-dir> <mountpoint> [fuse options]
 *   ccoup decls <project-dir> <file> [-D...]   list the declarations in a file
 *   ccoup deps <project-dir> <file> [-D...]    list what a file uses
 *   ccoup includes <project-dir> <file> [-D...]
 *                                      work out a file's #include lines
 *
 * Every real file and directory of the project is passed through as is.
 * One virtual tree is added on top:
 *
 *   /query/prefix/<prefix>.c   every managed declaration whose name starts
 *                              with <prefix>, concatenated (read only)
 *
 * A declaration lives in a file named <namespace>_<name>.<ext>, where the
 * namespace is struct, enum, function, global or typedef. Declarations are
 * found in include/<project_name>/ and src/managed/. Their file names are
 * trusted; files under src/unmanaged/ are parsed to find what they define.
 */
int main(int argc, char *argv[])
{
    int (*cmd)(const char *, const char *, char **, size_t) =
        argc < 2                         ? NULL
        : !strcmp(argv[1], "decls")    ? cmd_decls
        : !strcmp(argv[1], "deps")     ? cmd_deps
        : !strcmp(argv[1], "includes") ? cmd_includes
                                         : NULL;
    int bad = argc < (cmd ? 4 : 3);
    for (int i = 4; cmd && i < argc; i++) {
        bad |= strncmp(argv[i], "-D", 2) != 0 || !argv[i][2];
        argv[i] += 2;
    }
    if (bad) {
        fprintf(stderr,
                "usage: %s <project-dir> <mountpoint> [fuse options]\n"
                "       %s decls|deps|includes <project-dir> <file> "
                "[-D<name>[=<value>]...]\n",
                argv[0], argv[0]);
        return 2;
    }
    if (cmd)
        return cmd(argv[2], argv[3], argv + 4, (size_t)argc - 4);
    root_fd = open(argv[1], O_RDONLY | O_DIRECTORY);
    if (root_fd < 0) {
        perror(argv[1]);
        return 1;
    }
    /* Drop the project dir from argv; the rest goes to FUSE. */
    argv[1] = argv[0];
    return fuse_main(argc - 1, argv + 1, &fuse_ops, NULL);
}
