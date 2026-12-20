Verdict: incomplete
Commit: b48c3df1f7d3bf901b5138ad7effebd0aa970e7e

Criteria: (Tests are in /home/unicat/ccoup/.claude/worktrees/command-save/tests/. The worktree is clean and HEAD is as given. In a fresh clone, `make clean; make test` passed with status 0 and no compiler warnings. Since 50ad99c, the only change under `tests/` is lines added to `save.sh`, so nothing was made weaker. I also ran my own cases below, apart from the last mount cases, with an address/undefined-behaviour sanitizer build. It reported nothing outside the bundled MIR, whose reports I filtered out.)
1. Met. `save.sh`, "Ids of views that are printed without a mount" (from the cache, after touch, without the cache); `cache.sh` checks the first line for each query type.
2. Met. `save.sh`: "same id after a change", "same id for another query", "same id with other -D options", "a header added a declaration".
3. Met. `save.sh`: the 13 `scenario` calls compare whole `src` and `include` with a save by writing to a mount, from a file and from standard input.
4. Met. `save.sh`: `saved` compares every report with the real differences; also "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. NOT met for an undeclared name in changed unmanaged code, if there is a syntax error elsewhere in the same file; see Problems. The gap from the earlier verification is fixed: I repeated `nope`, then `nope2`, and both were told. Also met for managed code, for syntax errors next to old ones, and for edits that change the number of lines (`save.sh`, and tried).
6. Met. `save.sh`: "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. `save.sh`: "second save", "second rename" (reason has "gone"), "view from a mount that is gone".
8. Met. `save.sh`: "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing" (status 2).
9. Met, apart from the gap in 5, which is the same with a mount. `save.sh`: the `for mode in none mount` loop and `scenario`.
10. Met. `save.sh`: "view from before mounting" (changed body, and rename everywhere), "forgotten view", "forgotten view with another name".
11. Met. `save.sh`: "options from the cache"; also `options.sh`.
12. Met. `query.sh`, `cache.sh` and `paths.sh` check the list; `save.sh` checks that the report can't be written, appended to or deleted.
13. Met. `save.sh`: "saves at once", 5 rounds of 8 saves, exactly one succeeds.

Problems:
- **An undeclared name in changed unmanaged code is silently left out if the file has a syntax error anywhere else.** The output is then only `changed ...` with status 0, which looks like a clean save. Criterion 5 and the Output section ("one for each error in the saved code") have no such exception.
  - Case A, old syntax error. In a copy of `example/demo`, put this in `src/unmanaged/um.c`:
    `int um_twice(int x) { return x * 2; }`
    `int um_four(void) { return um_twice(2) + ; }`
    Run `ccoup query <project> depends_on um_twice`, change `x * 2` to `x * nope`, and save. Seen, without and with a mount: only `changed src/unmanaged/um.c`, status 0. The only hint is `// ccoup unparsed um.c` in the view, which was there before the save too.
  - Case B, with a mount, where the error is never told. Start with a correct `um_four`. In one save, write `x * nope` in `um_twice` and `um_twice(2) + ;` in `um_four`: only the syntax errors are told. Then repair `um_four` in the same view and save: only `changed src/unmanaged/um.c`. `nope` is still in the file, and `cc` rejects it. It isn't told now because `um_twice` was not changed by this second save. So the advice in `DETAILS.md`, "repair the syntax first", hides the error instead of showing it.
  - Managed code does tell this: the same two errors in `vec_grow` and `vec_push` were both told in the first save.
  - Cause: in `src/ccoup/function_ccoup_check_edits.h`, names are used only if there is no syntax error at all (`in_names = !found.len`).
  - `DETAILS.md` describes this as a limit, and `README.md` now points to it, but `proposal.md` doesn't have it.
  - Possible fix: if there are syntax errors, look for names again with the broken declarations blanked, as `ccoup_blank_lines` already does for the edited ones. With the broken line blanked by hand, `ccoup deps` did report `nope` (`unknown nope`). Names that only the blanked code declares must not be reported then. At least, the output should say that names in the file could not be checked.
  - Add tests for both cases. If the limit is to stay silent instead, that changes the proposal, which is for the user to decide.
- Nothing else has to be fixed. The other documented limit, a header that Ccoup can't find, did no harm where I tried it: with the `#include` in the unmanaged file itself, before or after the code, the view shows none of that file's code to edit. I found nothing in the diff that the proposal doesn't ask for. The change in `src/ccoup/function_ccoup_fuse_write.h` (closing after a failed write no longer saves part of the text) serves "a refused save changes nothing".
