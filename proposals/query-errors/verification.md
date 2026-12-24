Verdict: complete
Commit: ff2acf388c844d004d841a8da92b2684fd84089b

Criteria: HEAD is that commit and `git status` was clean before and after. `git diff 9da4208 HEAD` touches no file in `tests/`. `make clean`, a build, then `make test` exited 0, with every script passing. "Test" below is `tests/errors.sh`; "tried" is my own mount of a changed copy of the demo.
1. Met. Test section 1 compares with `ccoup decls`, also in a subdirectory, and section 7 with `-D` options. Tried with other broken files: same messages, order, lines and columns, with paths relative to the project.
2. Met. Test section 2, for a project header and a system header. Tried: `src/unmanaged/th.c:2:10: error in opening file nowhere.h`.
3. Met. Test section 3 (`user.c`, `sub/up.c`), and the broken `struct_vec.h` in section 4.
4. Met. Test section 4: edited on disk and through the mount, with the line in the file, and the same after mounting again.
5. Met. Test section 5: `call.c`, `var.c`, `both.c` (with a type error too), and `type.c`, which is empty.
6. Met. Test section 6: files without errors are there with size 0, and three rounds of making and fixing an error are each seen on the next read. Also for a header that changes.
7. Met. Test section 7: `need.c` and `level.c`, with and without `-D`.
8. Met. Test section 8 reads the errors of every file that a view calls `unparsed`, out of 17 kinds of broken file.
9. Met. Test section 9 covers paths that do not exist, writing, appending, making and deleting. Tried: a FIFO called `ff.c` does not exist; writing to and making an errors file fail with "Read-only file system".
10. Met. Test section 10, and the changed lists in `cache.sh`, `levels.sh`, `paths.sh`, `query.sh` and `plain.expected`. Tried: `errors` is in `/query`, not in `users=full`, and `users=full/errors` does not exist.
11. Met. Test section 11. Tried: `ls -la` of `errors/src/unmanaged` lists nothing.
12. Met. Test section 12: a path of more than 255 bytes works, the longest view name still exists, and longer ones do not.
13. Met. Test section 13 compares the project's files, and `failed`, `saved` and `checked`, before and after reading.
14. Met. Test section 14, not run as root: "Permission denied".

The diff against `main` has only what the proposal asks for: code, documentation, tests, the test's line in `Makefile`, and the proposal with its reviews. I read all of the code changes and saw no bugs. `clang-format` has no complaints.

Problems: none

Not a fault of this change: if a project is mounted on a directory inside its own `src/unmanaged/`, reading an errors file hangs and `timeout` cannot stop it. A build of `main` hangs in the same way when reading `/query/prefix/vec_push.c`. The documentation does not warn about it. My tries left two hung mounts, which I removed, by killing my own processes and aborting their two FUSE connections. My temporary files are deleted too. The worktree now has a fresh `build/` and `ccoup`, which git ignores.
