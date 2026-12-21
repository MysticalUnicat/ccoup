Verdict: complete
Commit: 2b76db3177d5dd0b4418b7614fa4536793738f82

Criteria:
Checks first:
- Worktree: `git status` is clean and HEAD is 2b76db3177d5dd0b4418b7614fa4536793738f82.
- Tests not weakened: `git diff 561d951 HEAD` changes no file under tests/. Against main, tests/options.sh and tests/paths.sh change only where `users=full` (now a real setting) is swapped for `colour=full`. The `--users=full` case in options.sh now counts as a valid setting. Everything else in tests/ is new: levels.sh, levels_save.sh, levels_project.sh (used by levels.sh and levels_save.sh), plain.sh with plain.expected, and kak.sh. The Makefile adds the four runnable ones.
- Test command: `make clean`, a build with 0 warnings, then `TMPDIR=/tmp make test`. It exited 0 and every script printed "all tests passed", including plain, kak, levels and levels_save. Afterwards nothing ccoup was mounted and no ccoup process was running.

Acceptance criteria:
1. Met. levels.sh `check` cases. I also ran `ccoup query example/demo depends_on vec_push --users=signature` myself: `vec_push` was shown in full, and `main` as `// ccoup demo function main signature` followed by `int main(void);`.
2. Met. levels.sh, the role table and `check <settings> <query> <roles>`. In the code, roles come from is_target/is_user/is_use, and `ccoup_is_same_block` stops a use within the same block from counting. Unmanaged lines with several declarations get the roles of all of them that the query picked.
3. Met. levels.sh `*` (all targets) cases. I also ran `src --targets=signature`: all 5 blocks were at signature (`struct vec;`, a static prototype, `extern int vec_pushes;`, two prototypes).
4. Met. levels.sh signature table at line 26, and "2 and 4. Errors in code" at line 406. `ccoup_is_signature_parsed` handles managed code with an error before its body.
5. Met. levels.sh marker checks. The declaration count in the first line is unchanged.
6. Met. levels.sh. I ran `related_to vec_push --detail=marker --users=signature` and the first line was `; users=signature; uses=marker (5 declarations)`.
7. Met. levels.sh, settings in either order in the path and as options; the first line is printed in fixed key order by `ccoup_print_settings`.
8. Met. levels.sh sections at lines 321 and 363, plus options.sh and paths.sh. I tried `--users=x` and `--users=marker --users=full`: both exit 2 with a message naming `users`. `decls --users=full` exits 2 with usage.
9. Met. plain.sh compares output with plain.expected, which was printed by e3516f2 (main). The existing tests are unchanged apart from the options.sh and paths.sh edits the criterion allows.
10. to 13. Met. levels_save.sh, in its write, mount and none modes. These include saving full blocks, refusing level changes (lines 190-195), a function called `signature`, and `depends_on` with `targets=signature` or `targets=marker` deleting nothing. In the code: `ccoup_check_levels` runs before `ccoup_restore_removed`; `ccoup_save_edits` deletes only full targets; `ccoup_find_moved` considers only full blocks; `ccoup_end_block` keeps empty blocks that have a level.
14. Met. levels_save.sh line 316, including the 240-character name with all three settings at signature. `ccoup_refuse_save` and `ccoup_read_failed` carry `v->settings`.
15. Met. levels.sh line 373: settings directories list the query types, `module` and `src.c`, and have no `failed` or `saved`; `ls /query` is unchanged.
16. Met. levels.sh line 387, including `module` and `src` with settings, which go through `/query/<settings>/...`.
17. Met. kak.sh; the new pattern in tools/ccoup.kak is `query/(\w+=\w+/)*(\w+/[^/]+|src)`.
18. to 20. Met. levels_save.sh lines 366-412. The content id now covers the settings while the hash stays the query's alone. Changed settings are refused as stale. Unknown or repeated settings, and a rename of `signature`, are refused with status 1 and a named reason. The printed current view keeps the settings, via `ccoup_view_path(path, query, settings)`.

Diff against main: it holds only what the proposal asks for: code, README.md, DETAILS.md, the comment and usage in function_main.c, tools/ccoup.kak, tests, and the proposal files. I found no bugs. One small difference: `ccoup_read_view_id` no longer cuts the line at NAME_MAX + 64 bytes. It parses the whole first line and still refuses a query longer than NAME_MAX, which leaves room for the settings as the proposal requires.

Problems: none

Files: proposal /home/unicat/ccoup/.claude/worktrees/detail-levels/proposals/detail-levels/proposal.md, tests /home/unicat/ccoup/.claude/worktrees/detail-levels/tests/levels.sh and /home/unicat/ccoup/.claude/worktrees/detail-levels/tests/levels_save.sh, test log /tmp/dl-test.log.
