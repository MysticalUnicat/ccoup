// ccoup
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_fuse_ops.h"
#include "ccoup/global_root_fd.h"
#include "function_cmd_decls.h"
#include "function_cmd_deps.h"
/* Ccoup, piece 1: a FUSE view of a "naked" Ccoup project.
 *
 *   ccoup <project-dir> <mountpoint> [fuse options]
 *   ccoup decls <project-dir> <file> [-D...]   list the declarations in a file
 *   ccoup deps <project-dir> <file> [-D...]    list what a file uses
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
    int decls = argc > 1 && strcmp(argv[1], "decls") == 0;
    int deps = argc > 1 && strcmp(argv[1], "deps") == 0;
    int bad = argc < (decls || deps ? 4 : 3);
    for (int i = 4; (decls || deps) && i < argc; i++) {
        bad |= strncmp(argv[i], "-D", 2) != 0 || !argv[i][2];
        argv[i] += 2;
    }
    if (bad) {
        fprintf(stderr,
                "usage: %s <project-dir> <mountpoint> [fuse options]\n"
                "       %s decls|deps <project-dir> <file> [-D<name>[=<value>]...]\n",
                argv[0], argv[0]);
        return 2;
    }
    if (decls)
        return cmd_decls(argv[2], argv[3], argv + 4, (size_t)argc - 4);
    if (deps)
        return cmd_deps(argv[2], argv[3], argv + 4, (size_t)argc - 4);
    root_fd = open(argv[1], O_RDONLY | O_DIRECTORY);
    if (root_fd < 0) {
        perror(argv[1]);
        return 1;
    }
    /* Drop the project dir from argv; the rest goes to FUSE. */
    argv[1] = argv[0];
    return fuse_main(argc - 1, argv + 1, &fuse_ops, NULL);
}
