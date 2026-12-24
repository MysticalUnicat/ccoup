Verdict: complete
Commit: 4a9142015b82b88cf2dfbbefcd4871bf60053628

Preconditions:
- `git status` is clean and HEAD is 4a9142015b82b88cf2dfbbefcd4871bf60053628.
- `git diff 2172c82 HEAD` does not touch any file under `tests/`, so no test was made weaker.
- I ran `make clean`, then `make` (no compiler warnings), then `make test`: exit 0. Every script passed, including tests/check.sh. tests/options.sh passed on the first run. No ccoup processes were left behind.

Criteria (tests are in /home/unicat/ccoup/.claude/worktrees/save-preview/tests/check.sh unless another file is named):
1. Met. The `kind` cases cover a changed body, a new declaration, a rename, a move, a removed target, unmanaged code, an undeclared name in unmanaged code, and a rename of a header that unmanaged code includes by hand. `same_as_save` diffs each check's report against the save that follows. I also tried a rename by hand: check and save printed the same 6 lines, status 0.
2. Met. `snap`/`unchanged` compares every path, size, time and checksum (cache excluded) and the temporary directory. By hand, the file times were unchanged after a check.
3. Met. `twice` checks each case twice and diffs the reports, then `same_as_save` saves.
4. Met. The "rename only in its own block" loop, in prefix vec_ and depends_on vec_push views, finds errors for main (in the view, block unchanged) and vec_fill (not in the view). An error main had before (`nope_old`) is not reported. Real saves give the same lines, both by command (`same_as_save`) and in `/query/saved/<id>/report`, which matches the settled point.
5. Met. The "managed code with an error" case expects `^error demo function vec_push: line N:` and status 0.
6. Met. The `refused` cases cover a stale view, an unknown id, a syntax error in unmanaged code, two definitions, a non-hex id, text that is not a view, a changed block that is not full, and an unknown setting. `reasons_of_save` checks that these are the save's own reasons, with status 1. By hand, a stale view and text that is not a view both gave `refused ...` lines with status 1. One limit: the unknown-setting case runs only without a mount, because in a mount a real save goes by id and does not refuse it either, so check and save still agree.
7. Met. `brings_back` covers all four variants (plain, changed, renamed in the code with the marker as it was, an enum with a user of its constants changed, and something it uses renamed). The files are reported `new`, are absent after the check, and are present after the save.
8. Met. The loops run with `mode` none and mount, and with `set` '' and users=signature.
9. Met. The tests write to `/query/check/<id>.c` and read `/query/checked/<id>/report`. A stale view of more than 4096 bytes closes fine, gets `refused` lines and nothing in /query/failed. Another id gives EINVAL. By hand, the write succeeded, the report was correct and /query/failed was empty.
10. Met. tests/check.sh, plus the updated listings in cache.sh, levels.sh, paths.sh, query.sh and plain.expected, show `check` and `checked` in /query and neither in settings directories.
11. Met. All four placements of `--check` pass. Other commands and wrong calls give status 2. By hand, `query ... --check` printed usage with status 2.
12. Met. The `two_definitions` and `syntax_error` loop checks that `changes` is empty after a refused save that would bring a declaration back.
13. Met. tests/promote.sh `listed` compares the output with what actually changed, and the say_hello header is no longer listed. The DETAILS.md example is updated to match.
14. Met. tests/kak.sh checks that the new pattern in tools/ccoup.kak skips `query/check/` and still matches views with zero, one and two settings.
15. Met. The "typedef brought back, with unmanaged code that uses it" case gives no `error` line, both checked and saved.

The rest of the diff, `git diff main...HEAD`, sticks to the proposal: the split into base, plan and write, the unified report and `ccoup_append_file_errors`, the mount entries, and updates to README.md, DETAILS.md (with the three silent cases), the comment and usage in function_main.c, and the kak hook. Of the implementer's three additions, I tried two and they behave as described: mode 0200, and reading the file gives nothing. The third (ESTALE) I read in the code but did not try. I saw no bugs that block this.

One small difference from "reading it gives nothing": if `/query/check/<id>.c` is opened O_RDWR, whatever was written to that open file can be read back from it before closing. I saw `read: b'abc'`, and closing then failed with EINVAL as expected. A plain read-only open is empty. This is minor and needs no fix.

Problems: none
