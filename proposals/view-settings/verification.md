Verdict: complete
Commit: ea8da776bc779eac7f9631e1a7ab0685d03142f8

Criteria:
(All named tests passed in `make clean && make test`, exit status 0, no compiler warnings. The tree was clean and HEAD correct before and after.)

1. Met. `all_same` in `tests/paths.sh` compares both pairs, in a project with two modules. I also mounted the demo project and diffed them: only the id in the first line differs.
2. Met. `tests/paths.sh` saves through both paths and checks the project files. It also adds `// ccoup function fresh` in `/query/module/demo.c`, which goes to `demo` while `lib_1` and `lib_2` exist.
3. Met. The last part of `tests/paths.sh` compares `current.c` with `/src/demo.c` after a refused save.
4. Met. `tests/paths.sh` checks both listings, including after a module is added and with a directory that is not a module. `tests/query.sh` and `tests/cache.sh` check the new `/query` list. My own `ls -la` showed the same.
5. Met. `tests/paths.sh` checks all three paths; I also got "No such file or directory" for each.
6. Met. `anywhere` in `tests/options.sh` puts `-DEXTRA=3` at each position for all five commands, and compares output, messages, status and project files. Each run uses a fresh unmounted copy without `.ccoup-cache.db`. The effect of the option is checked against runs without it.
7. Met. `unknown`, `refused` and `named` in `tests/options.sh` check this at every position, and that no files change. By hand, `--users=full` at the start and at the end both gave `there is no setting "users"` and status 2.
8. Met. `tests/options.sh` covers too few and too many words, with and without `-D`, and mounting and `new` with `-D` and `-o fsname=...`. An unknown option when mounting still reaches FUSE.

Other checks:
- Tests: `git diff 19af290 HEAD` shows no change in `tests/`. The tests commit itself only changed the two `/query` listings that criterion 4 names, added two test files, and ran them from the `Makefile`.
- Scope: `git diff main...HEAD` has only what the proposal asks for, plus its own files in `proposals/view-settings/`. `.claude/workflow.json` differs from the tests commit only through the merge of `main`. The documentation, comment and usage changes that the proposal lists are there.
- Bugs: I saw none. Creating, removing and renaming files under `/query/module` is refused as a read-only file system.

Problems: none
