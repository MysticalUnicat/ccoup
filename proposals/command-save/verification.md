Verdict: incomplete
Commit: da324add39cea2c32d81381047d8fb4f1829f927

Criteria: (tests are in /home/unicat/ccoup/.claude/worktrees/command-save/tests/. `make clean && make test` passed with status 0 and no compiler warnings. The tree is clean, HEAD is as given, and no file under `tests/` changed since the tests commit.)
1. Met. `save.sh`, "Ids of views that are printed without a mount" (from the cache, after touch, without the cache); `cache.sh` checks the first line for every query type.
2. Met. `save.sh`: "another id after putting a file back", "same id for another query", "same id with other -D options", "a header added a declaration" (refused, files unchanged).
3. Met. `save.sh`, the 13 `scenario` calls. Each compares the whole `src` and `include` with a save by writing to a mount, from a file and from standard input.
4. Met. `save.sh`: `saved`/`report` compare the report with the real differences; also "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. NOT met for unmanaged code. It is met for managed code (`save.sh` "code with an error", without and with a mount). An error in unmanaged code is saved with status 0 but without an `error` line; see Problems.
6. Met. `save.sh`: "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. `save.sh`: "second save", "second rename" (reason has "gone"), "view from a mount that is gone".
8. Met. `save.sh`: "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing" (status 2).
9. Met, apart from the gap in 5, which is the same with a mount. The `for mode in none mount` loop and `scenario` run both ways; the second save succeeds and changes nothing.
10. Met. `save.sh`: "view from before mounting" for a changed body and for a rename everywhere; "forgotten view", "forgotten view with another name". I also tried the rename giving the mount itself as the project: it printed the view of the old name, status 1.
11. Met. `save.sh` "options from the cache".
12. Met. `query.sh`, `cache.sh` and `paths.sh` check the list; `save.sh` checks that the report can't be written, appended to or deleted.
13. Met. `save.sh` "saves at once": 5 rounds of 8 saves, exactly one succeeds.

Problems:
- **Errors in unmanaged code are not reported.** Criterion 5 says "Code with an error is saved, with an `error` line that names its marker", and the Output section says "one for each error in the saved code". Neither makes an exception for unmanaged code.
  - To reproduce: put `int um_twice(int x) { return x * 2; }` and `int um_four(void) { return um_twice(2); }` in `src/unmanaged/um.c` of a copy of `example/demo`. Run `ccoup query demo depends_on um_twice`, change `x * 2` to `x * ;`, and run `ccoup save`.
  - Seen, without and with a mount: only `changed src/unmanaged/um.c`, status 0. `cc` rejects the saved file. The next query has 0 declarations and only `// ccoup unparsed um.c`, so the user is never told what is wrong.
  - Cause: in `/home/unicat/ccoup/.claude/worktrees/command-save/src/ccoup/function_ccoup_save_edits.h`, the `error` lines come only from `errors[i]` for `i < n_managed`. `ccoup_plan_unmanaged` does not check the new text.
  - An undeclared name in unmanaged code also gives no `error` line. I did not check whether managed code reports that kind of error.
  - Mounts did not check unmanaged code before this change either, so this is missing from the new command rather than something it broke.
  - Fix: report these errors, with a test. If unmanaged code is meant to be left out, that is a change of the proposal for the user to decide. `README.md` ("prints the files that changed and the errors in the code") and `DETAILS.md` would then have to say so too.
- Nothing else has to be fixed. I found nothing in the diff that the proposal doesn't ask for. The change in `function_ccoup_fuse_write.h` (closing after a failed write doesn't save part of the text) is needed for "a refused save changes nothing"; a view of about 70 MB saved in a mount was refused with "File too large".
