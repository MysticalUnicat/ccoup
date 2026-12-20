Verdict: incomplete
Commit: cdccaf858e0c077c480b1464fbb8e359b44504e9

Criteria: (Tests are in /home/unicat/ccoup/.claude/worktrees/command-save/tests/. The worktree is clean and HEAD is as given. In a fresh clone, `make test` passed with status 0 and no compiler warnings. No file under `tests/` changed between 71e1e9d and HEAD. "Both modes" means `save.sh` runs the case without a mount and with one.)

Assertions that 71e1e9d removed or replaced. Each contradicts the proposal as it is now:
- `run.sh`, `bad.c` shown with 2 declarations: contradicts 14.
- `save.sh`, unmanaged syntax errors saved with an `error` line, also next to an old one and over several saves in a mount: contradicts 15.
- `save.sh`, a view that shows code from a file with a syntax error: contradicts 14.
- The case "right and wrong" is kept, with an undeclared name instead of a syntax error.

1. Met. `save.sh`, "Ids of views": from the cache, after `touch`, without the cache. Also `cache.sh`, first lines.
2. Met. `save.sh`: "same id after a change", "same id for another query", "same id with other -D options", "a header added a declaration".
3. Met. `save.sh`: the 13 `scenario` calls compare whole `src` and `include` with a save by writing to a mount.
4. Met. `save.sh`: `report` and `saved`, "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. Met. `save.sh`: "code with an error", "managed code with an undeclared name", "right and wrong", "undeclared name ...", the `nope`/`old` loop. I also tried an edit that adds lines, and the marker and line were right. Case B of the earlier verification is fixed: the syntax error is refused, and after its repair `nope` is told.
6. Met. `save.sh`: "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. `save.sh`: "second save", "second rename", "view from a mount that is gone".
8. Met. `save.sh`: "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing".
9. Met for 3 to 8. `save.sh`, both modes.
10. Met. `save.sh`: "view from before mounting" (changed body, and renamed), "forgotten view", "forgotten view with another name".
11. Met. `save.sh`: "options from the cache"; also `options.sh`.
12. Met. `query.sh`, `cache.sh` and `paths.sh` check the list; `save.sh` checks that the report can't be written.
13. Met. `save.sh`: "saves at once", 5 rounds of 8.
14. Met. `save.sh`: "error before/after/header the code", also from the cache and after a repair; `run.sh`, `bad.c`.
15. NOT met in the case under Problems: a save that leaves a syntax error in a changed unmanaged file succeeds. Otherwise met. `save.sh`: "syntax error", "syntax error further down", "missing brace", "syntax error next to correct managed code", "syntax error written" (EINVAL), "syntax error repaired".
16. NOT met in the case under Problems: correct unmanaged code that needs the managed change is refused. Otherwise met. `save.sh`: "typedef removed", "typedef renamed", "managed typedef and code that needs it".
17. Met if the unmanaged code has the `#include` itself. `save.sh`: "rename with a header included by hand", "renamed again"; `remove.sh`. Not through a header as under Problems.
18. Met. `promote.sh`, "a broken file". I also ran the binaries of `main` and HEAD on a project with such a file (list, `global bb`, `function say_hello`): same output, status and files.
19. Met. `save.sh`: "files made during saves", 40 rounds. `ccoup_root_fd` is now set only in `ccoup_open_project`.
20. Met as far as it is tested. `save.sh`: the loop over `../../x.h`, `../../extra/z.h`, `../../../y.h`. Its headers only have a typedef of their own. If such a header includes a managed header by a relative path, the file is not checked correctly, see Problems.

Problems:
- **The syntax check can read the old version of a managed header, so correct saves are refused and broken ones are accepted.**
  - Cause: `ccoup_make_copy` (/home/unicat/ccoup/.claude/worktrees/command-save/src/ccoup/function_ccoup_make_copy.h) makes one symbolic link for each other directory in the project root. In the copy, `extra/z.h` with `#include "../include/demo/typedef_num_t.h"` therefore leads through the link `extra` back to the real project, where the header is still as before the save.
  - This goes against "with everything else that the save changes, such as a typedef in a managed header", and "the same headers as the file does in the project, other than those that the save removes".
  - Setup, in a copy of `example/demo`. Each managed header also starts with `// ccoup` and `#pragma once`:
    - `include/demo/typedef_cnt_t.h`: `typedef int cnt_t;`
    - `include/demo/typedef_num_t.h`: `typedef int num_t;`
    - `extra/z.h`: `#include "../include/demo/typedef_num_t.h"`
    - `src/unmanaged/num.c`: `#include "../../extra/z.h"`, then `int um_num(num_t n) { return n; }`
  - All three cases below gave the same result without and with a mount:
    - **Correct code is refused (16).** In the view `depends_on num_t`, change the typedef to `typedef cnt_t num_t;` and the body to `{ cnt_t c = n; return c; }`. Seen: status 1, `unmanaged function num.c:2-num.c:2: line 2: syntax error on identifier`. With the same end result written by hand, `ccoup decls` and `cc` accept the file.
    - **Broken code is saved (15).** Start from that end result, change the typedef back to `int`, and make any edit to the body that still uses `cnt_t`. Seen: status 0, two `changed` lines, no `error` line. `ccoup decls` then reports a syntax error in `num.c`.
    - **Renaming `num_t` everywhere is refused**, with a syntax error. By the rule about an `#include` that isn't found, it should be saved with an `error` line.
  - With `#include "demo/typedef_num_t.h"` in `extra/z.h` instead, the first and the last case work as they should. So only relative paths from a directory outside `src` and `include` are affected.
  - Possible fix: make real directories with links to their files for the others too, as `ccoup_link_tree` does for `src` and `include`. Directories such as `.git` and `build` could stay links, to keep it fast.
  - Add tests for the three cases.
- I found nothing else that has to be fixed, and nothing in the diff that the proposal doesn't ask for. An address/undefined-behaviour sanitizer build showed no reports for these save and rename cases, leaving out lines about the bundled MIR and with leak checking off.
