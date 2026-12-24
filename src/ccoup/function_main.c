// ccoup
#include <fuse3/fuse.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/global_ccoup_fuse_ops.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_cmd_decls.h"
#include "function_ccoup_cmd_deps.h"
#include "function_ccoup_cmd_includes.h"
#include "function_ccoup_cmd_promote.h"
#include "function_ccoup_cmd_query.h"
#include "function_ccoup_cmd_save.h"
#include "function_ccoup_new_project.h"
#include "function_ccoup_open_db.h"
#include "function_ccoup_open_project.h"
#include "function_ccoup_read_setting.h"
/* Ccoup, piece 1: a FUSE view of a "naked" Ccoup project.
 *
 *   ccoup <project-dir> <mountpoint> [-D...] [fuse options]
 *   ccoup new <project-dir> <mountpoint> [-D...] [fuse options]
 *                                      make an empty project and mount it
 *   ccoup query <project-dir> <query> [<name>] [--<setting>=<level>...] [-D...]
 *                                      print a view, see below
 *   ccoup save <project-dir> [<file>] [--check] [-D...]
 *                                      save a view from a file or standard input; with
 *                                      --check, only print what that would do
 *   ccoup decls <project-dir> <file> [-D...]   list the declarations in a file
 *   ccoup deps <project-dir> <file> [-D...]    list what a file uses
 *   ccoup includes <project-dir> <file> [-D...]
 *                                      work out a file's #include lines
 *   ccoup promote <project-dir> [<type> <name> [<module>]] [-D...]
 *                                      make an unmanaged declaration managed, or
 *                                      list those that can be, and what blocks the rest
 *   ccoup promote <project-dir> --all [<module>] [-D...]
 *                                      make all managed that can be
 *
 * The options of these commands can be anywhere after their name. A project or file
 * whose name starts with "-" is given as "./<name>".
 *
 * Every real file and directory of the project is passed through as is.
 * Added on top are views of many declarations, which can be saved:
 *
 *   /query/prefix/<prefix>.c     those whose name starts with <prefix>
 *   /query/with_dep/<name>.c     those with that name, and what they use
 *   /query/depends_on/<name>.c   those with that name, and what uses them
 *   /query/related_to/<name>.c   all of those
 *   /query/module/<module>.c     everything in a module, also /src/<module>.c
 *   /query/src.c                 everything managed, also /src.c
 *   /query/failed/<id>/          what could not be saved, and why
 *   /query/saved/<id>/report     what the last save of a view changed, and errors
 *   /query/check/<id>.c          write a view here to find out what saving it would do,
 *   /query/checked/<id>/report   which is then here; nothing is changed
 *
 * Settings say how much of each declaration a view shows. They are directories in /query
 * before the query, in any order, like /query/users=signature/depends_on/<name>.c, and
 * options of "ccoup query", like --users=signature:
 *
 *   targets=<level>   what a view is about; in prefix, module and src, everything
 *   users=<level>     what uses a target
 *   uses=<level>      what a target uses
 *   detail=<level>    users and uses, unless they are given themselves
 *
 * The levels are full, the default, signature (the comment above it, and a prototype, an
 * extern declaration or "struct <name>;"), and marker (only the "// ccoup" line). Only what
 * is shown in full can be changed by a save; the rest can be left out.
 *
 * "ccoup query" prints the same views: "prefix <prefix>", "depends_on <name>" and so
 * on, "module <module>", or "src". "ccoup save" saves them, with or without a mount, and
 * "ccoup save --check" prints the same lines that a save would, or the reasons why it would
 * be refused after "refused ", and exits with 0, 1 if it would be refused, or 2 if it cannot
 * check. Unlike a save, it does not print the view as it is now when the files have changed.
 * What was found in files is cached in .ccoup-cache.db in the project.
 *
 * A declaration lives in a file named <namespace>_<name>.<ext>, where the
 * namespace is struct, enum, function, global or typedef. Declarations are
 * found in the directories of include/ and src/, one for each module. Their file
 * names are trusted; files under src/unmanaged/ are parsed to find what they
 * define. Views leave out those with a syntax error, and saving one is refused.
 */
int main(int argc, char *argv[]) {
  int is_new = argc > 1 && strcmp(argv[1], "new") == 0;
  if (is_new) { /* the rest is the same */
    argv[1] = argv[0];
    argv++;
    argc--;
  }
  int (*cmd)(const char *, const char *, char **, size_t) = argc < 2 || is_new             ? NULL
                                                            : !strcmp(argv[1], "decls")    ? ccoup_cmd_decls
                                                            : !strcmp(argv[1], "deps")     ? ccoup_cmd_deps
                                                            : !strcmp(argv[1], "includes") ? ccoup_cmd_includes
                                                                                           : NULL;
  int is_promote = !is_new && argc > 1 && strcmp(argv[1], "promote") == 0;
  int is_query = !is_new && argc > 1 && strcmp(argv[1], "query") == 0;
  int is_save = !is_new && argc > 1 && strcmp(argv[1], "save") == 0;
  int is_mount = !cmd && !is_promote && !is_query && !is_save;
  int n = is_mount ? 3 : 2, bad = argc < n; /* words, from here on without options */
  int is_check = 0, is_all = 0;
  struct ccoup_settings settings = {0};
  struct ccoup_buf setting_error = {0};
  ccoup_project_defines = calloc((size_t)argc + 1, sizeof *ccoup_project_defines);
  if (!ccoup_project_defines) {
    return 1;
  }
  for (int i = n; i < argc; i++) {
    if (strncmp(argv[i], "-D", 2) == 0 && argv[i][2]) {
      ccoup_project_defines[ccoup_n_project_defines++] = argv[i] + 2;
    } else if (is_save && strcmp(argv[i], "--check") == 0) {
      is_check = 1;
    } else if (is_promote && strcmp(argv[i], "--all") == 0) {
      is_all = 1;
    } else if (!is_mount && argv[i][0] == '-') {
      int is_setting =
        is_query && strncmp(argv[i], "--", 2) == 0 && strcspn(argv[i] + 2, "=") > 0 && strchr(argv[i], '=');
      bad |= !is_setting;
      if (is_setting && !setting_error.len) {
        ccoup_read_setting(&settings, argv[i] + 2, strlen(argv[i] + 2), &setting_error);
      }
    } else {
      argv[n++] = argv[i]; /* when mounting, for FUSE */
    }
  }
  int is_src = is_query && n > 3 && strcmp(argv[3], "src") == 0;
  int has_name = is_promote && !is_all && n > 3;
  int has_file = is_save && n > 3;
  int has_module = is_promote && n > (is_all ? 3 : 5);
  if (!is_mount) {
    bad |= n != (is_query     ? (is_src ? 4 : 5)
                 : is_save    ? (has_file ? 4 : 3)
                 : is_all     ? (has_module ? 4 : 3)
                 : is_promote ? (has_module ? 6
                                 : has_name ? 5
                                            : 3)
                              : 4);
  } else if (!bad) {
    argv[argc = n] = NULL;
  }
  if (setting_error.len) {
    fputs(setting_error.data, stderr);
    return 2;
  }
  if (bad) {
    fprintf(stderr,
            "usage: %s [new] <project-dir> <mountpoint> [-D<name>[=<value>]...] "
            "[fuse options]\n"
            "       %s decls|deps|includes <project-dir> <file> "
            "[-D<name>[=<value>]...]\n"
            "       %s query <project-dir> prefix|with_dep|depends_on|related_to|module <name> "
            "[--<setting>=<level>...] [-D<name>[=<value>]...]\n"
            "       %s query <project-dir> src [--<setting>=<level>...] [-D<name>[=<value>]...]\n"
            "       %s save <project-dir> [<file>] [--check] [-D<name>[=<value>]...]\n"
            "       %s promote <project-dir> [<type> <name> [<module>]] "
            "[-D<name>[=<value>]...]\n"
            "       %s promote <project-dir> --all [<module>] [-D<name>[=<value>]...]\n"
            "The options of a command can be anywhere after its name. The settings of query are\n"
            "targets, users, uses and detail, and their levels full, signature or marker. With\n"
            "--check, save only prints what it would do.\n",
            argv[0], argv[0], argv[0], argv[0], argv[0], argv[0], argv[0]);
    return 2;
  }
  if (is_query) {
    return !ccoup_open_project(argv[2]) ? 1 : ccoup_cmd_query(argv[2], argv[3], is_src ? NULL : argv[4], &settings);
  }
  if (is_save) {
    return !ccoup_open_project(argv[2]) ? (is_check ? 2 : 1)
                                        : ccoup_cmd_save(argv[2], has_file ? argv[3] : NULL, is_check);
  }
  if (cmd == ccoup_cmd_includes && access(argv[2], F_OK) == 0 && ccoup_open_project(argv[2])) {
    ccoup_open_db(CCOUP_DB_SHARE);
  }
  if (cmd) {
    return cmd(argv[2], argv[3], ccoup_project_defines, ccoup_n_project_defines);
  }
  if (is_promote) {
    if (!ccoup_open_project(argv[2])) {
      return 1;
    }
    ccoup_open_db(CCOUP_DB_SHARE);
    return ccoup_cmd_promote(has_name ? argv[3] : NULL, has_name ? argv[4] : NULL, has_module ? argv[n - 1] : NULL,
                             is_all);
  }
  if (is_new && ccoup_new_project(argv[1], argv[2]) != 0) {
    return 1;
  }
  if (!ccoup_open_project(argv[1])) {
    return 1;
  }
  /* The rest of argv goes to FUSE, without the project dir. A view that is being made can need
   * a header through the mount, if that is over the project, while any number of other requests
   * wait for the view. So they must not use up the threads. */
  if (fuse_version() >= 312) { /* before, there was no limit */
    argv[1] = "-omax_threads=100000";
    return fuse_main(argc, argv, &ccoup_fuse_ops, NULL);
  }
  argv[1] = argv[0];
  return fuse_main(argc - 1, argv + 1, &ccoup_fuse_ops, NULL);
}
