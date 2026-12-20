Verdict: complete
Commit: f96b49de30291a40130a4a60b2f11cd5416f72aa

Criteria: (Test names are from /home/unicat/ccoup/.claude/worktrees/command-save/tests/save.sh unless another file is named.)

Checks before the criteria:
- The worktree is clean and HEAD is as given.
- In a fresh clone, `make test` passed at the first try (status 0, no warnings, 3 min). The `fusermount3` "busy" failure in options.sh did not occur.
- `save.sh` also passed with an address/undefined-behaviour sanitizer build, with no reports. Leak checking was off.
- Tests since 71e1e9d: `decls.sh`, `deps.sh`, `promote.sh` and `save.sh` changed, and nothing is weaker. Cases were added; the other edits are cleanup, timeouts, `find -xdev`, and checks moved into helper functions with the same assertions.
- Assertions that 71e1e9d removed each contradict the proposal as it is now:
  - `run.sh`, declarations of `bad.c` shown: contradicts 14.
  - `save.sh`, unmanaged syntax errors saved with an `error` line: contradicts 15.
  - `save.sh`, code shown from, or saved next to, an old syntax error: contradicts 14 and 15.
  - "right and wrong" is kept, with an undeclared name instead.

1. Met. "Ids of views" (`again`: cache, `touch`, without the cache); `cache.sh`, first lines.
2. Met. "same id after a change", "same id for another query", "same id with other -D options", "a header added a declaration".
3. Met. The 13 `scenario` calls compare whole `src` and `include` with a save by writing to a mount.
4. Met. `saved`/`report`; "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. Met. "code with an error", "managed code with an undeclared name", "right and wrong", and the undeclared-name cases.
6. Met. "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. "second save", "second rename", "view from a mount that is gone". I also tried the second save and the id of a mount that is gone by hand.
8. Met. "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing". I also tried most of these by hand.
9. Met. The loop over `none` and `mount`.
10. Met. "view from before mounting" (both edits), "forgotten view", "forgotten view with another name". I also tried the renamed view by hand.
11. Met. "options from the cache"; `options.sh`.
12. Met. `query.sh`, `cache.sh`, `paths.sh`; "the report can be written" and the checks after it.
13. Met. "saves at once", 5 rounds of 8.
14. Met. "error before/after/header the code", also from the cache and after a repair; `run.sh`, `bad.c`.
15. Met. "syntax error", "syntax error further down", "missing brace", "syntax error written", "syntax error repaired", and "mounted over demo/par/up".
16. Met. "typedef removed", "typedef renamed", "managed typedef and code that needs it", "code that needs a managed change through/by an absolute path in ...". By hand, also through a linked header and a linked directory.
17. Met. "rename with a header included by hand", "renamed again", "managed typedef renamed that ... includes", "typedef renamed from ..."; `remove.sh`.
18. Met. `promote.sh`, "a broken file". I also ran the binaries of main and HEAD on a copy of Ccoup with a broken file added: `promote` and, for 6,000 lines of output, `decls` and `deps` were identical.
19. Met. "files made during saves", 40 rounds.
20. Met. The loop over `../../x.h`, `../../extra/z.h`, `../../../y.h`.

The three problems in the old verification.md are fixed, and each has tests: mounts above the project, headers found from the current directory, and absolute `#include` paths.

The known differences:
- **Hook instead of a temporary copy:** it behaves as the proposal asks, and `ccoup_root_fd` is never changed. The text of the proposal ("It is checked in a temporary copy ...") is still not what the code does, and the user has not answered that. The hook is only set for the check of a save.
- **Changes to the mount:** I found no harm to ordinary mounts. I compared main and HEAD on a copy of Ccoup:
  - 120 views read at once took 6.8 s on main and 7.1 s on HEAD, with the same sizes. 60 parallel walks gave the same content.
  - 200 files made and renamed in parallel were all there.
  - `-s` and a user's own `-omax_threads=3` still work, and so does reading a view from another pid namespace.
  - One difference: after 120 requests at once, HEAD keeps about 120 idle threads (main 12), and in that test it took 1.3 s to end after unmounting, instead of 0.1 s.
- **Mounted over or inside itself:** with 40 view readers and 40 `ls` at once, for each of parent, grandparent, itself and inside, nothing hung. A correct save worked and a syntax error was refused.

Not caused by this change: mounting a project over itself with `-s` (one thread) hangs when a view needs a header by its absolute path. Main does the same.

Problems: none
