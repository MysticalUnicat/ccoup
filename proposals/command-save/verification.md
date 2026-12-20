Verdict: incomplete
Commit: f71aa22c71598026f7396b3a9dada51f01bf71c7

Criteria: (Tests are in /home/unicat/ccoup/.claude/worktrees/command-save/tests/. `make clean && make test` passed with status 0 and no compiler warnings. The tree is clean and HEAD is as given. Since 50ad99c the only change under `tests/` is lines added to `save.sh`; nothing was made weaker.)
1. Met. `save.sh`, "Ids of views that are printed without a mount" (from the cache, after touch, without the cache); `cache.sh` checks the first line for each query type.
2. Met. `save.sh`: "same id after a change", "same id for another query", "same id with other -D options", "a header added a declaration" (refused, files unchanged).
3. Met. `save.sh`, the 13 `scenario` calls. Each compares the whole `src` and `include` with a save by writing to a mount, from a file and from standard input.
4. Met. `save.sh`: `saved` compares each report with the real differences; also "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. NOT met for unmanaged code whose file already had an error of the same kind; see Problems. Met for managed code and for the first error in a correct unmanaged file (`save.sh` "code with an error", "unmanaged code with an error", "unmanaged code, right and wrong"; I also tried both).
6. Met. `save.sh`: "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. `save.sh`: "second save", "second rename" (reason has "gone"), "view from a mount that is gone".
8. Met. `save.sh`: "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing" (status 2).
9. Met, apart from the gap in 5, which is the same with a mount. `save.sh`: the `for mode in none mount` loop and `scenario`.
10. Met. `save.sh`: "view from before mounting" (changed body, and rename everywhere), "forgotten view", "forgotten view with another name".
11. Met. `save.sh`: "options from the cache".
12. Met. `query.sh`, `cache.sh` and `paths.sh` check the list; `save.sh` checks that the report can't be written, appended to or deleted.
13. Met. `save.sh`: "saves at once", 5 rounds of 8 saves, exactly one succeeds.

Problems:
- **Errors in unmanaged code are silently left out if the file already had one of the same kind.** Criterion 5 and the Output section ("one for each error in the saved code") make no such exception. A failed attempt to fix an error therefore looks like a success.
  - To reproduce, in a copy of `example/demo`, put this in `src/unmanaged/um.c`:
    `int um_twice(int x) { return x * 2; }`
    `int um_four(void) { return um_twice(2); }`
  - Run `ccoup query <project> depends_on um_twice`, change `x * 2` to `x * nope`, and save. This is right: `error unmanaged function um.c:1-um.c:1: line 1: nothing declares nope`.
  - Print the view again, change `nope` to `nope2`, and save. Seen, without and with a mount: only `changed src/unmanaged/um.c`, status 0. `nope2` is new and made by this save, but is not told.
  - The same edits in managed code (`vec_push`) give an `error` line each time, for undeclared names and for syntax.
  - Cause: `src/ccoup/function_ccoup_note_checks.h` turns off a whole kind of check if the file has any error of that kind before the save. From reading the code, not tried: an old syntax error turns off both kinds, if the view still shows something of that file to edit.
  - `DETAILS.md` describes this as a limit ("none of that kind are"), but the proposal doesn't have it, and `README.md` says without exception that `save` prints "the errors in the code". The output gives no hint that checking was skipped.
  - Fix, with a test for a second save of a file that has an error: for example, compare the errors from before and after, and tell those that are new or in the edited declarations. At least say in the output that the file could not be checked. If the limit is to stay as it is, that changes the proposal, which is for the user to decide; `README.md` then has to say it too.
- Nothing else has to be fixed. I found nothing in the diff that the proposal doesn't ask for. The change in `src/ccoup/function_ccoup_fuse_write.h` (closing after a failed write no longer saves part of the text) is needed for "a refused save changes nothing".
