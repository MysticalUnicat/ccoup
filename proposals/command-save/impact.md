Verdict: go
Summary: The problem is real, and the new rule for unmanaged files with syntax errors closes the silent gap that the last verification found. It narrows documented behaviour, but the proposal says so, records it as the user's decision, and names the tests and documentation that change. I read the code, documentation and tests, and ran nothing.

(Paths are below /home/unicat/ccoup/.claude/worktrees/command-save/.)

Must fix: none

Consider:

- **The exception for a missing `#include` is wider than the text says.**
  - "Nothing after it was checked" seems too weak. `proposals/command-save/verification.md:31` saw none of the file's code in the view, wherever the `#include` was. So a syntax error above the `#include` would probably be saved unnoticed too. The `error` line should say that the file was not checked.
  - "It can only be missing because of the save" is not true in a mount. A remembered view can be saved again after the header is gone, as `tests/remove.sh:33` and `:41` do. Every later save of that file through that view then skips the syntax check, until the `#include` is repaired. That is acceptable, but should be stated, and the `error` line should come each time.

- **Renaming an unmanaged typedef everywhere can now be refused.**
  - Views don't show hand-written prototypes or macros in unmanaged files (`README.md:51-53`, `DETAILS.md:241`). If a prototype in the same file uses the typedef, the file would no longer parse after the rename, so the save is refused. Today it is saved and the prototype is repaired afterwards.
  - This follows from criterion 16, but "What follows from this" doesn't mention it. It also belongs in those two places in the documentation.

- **Keep the filter to views.**
  - `ccoup_load_graph` is shared by views (`src/ccoup/function_ccoup_render_view.h:23`), the search for a query by its hash (`src/ccoup/function_ccoup_find_query.h:35`) and `promote` (`src/ccoup/function_ccoup_cmd_promote.h:21`).
  - Dropping the declarations in `src/ccoup/function_ccoup_scan_unmanaged_file.h` would change the "N of M" count that `promote` prints (`src/ccoup/function_ccoup_cmd_promote.h:43-52`), and what `promote <type> <name>` finds. The proposal says `promote` doesn't change, so it should say where the filter goes, or have a criterion for it.

- **More files can be left out than the two kinds listed.**
  - A file that only parses with the project's `-D` options is hidden when they aren't given.
  - The proposal doesn't say whether a syntax error in an included header, such as one of another library, hides the file. The parser returns one result for the file and its headers together (`src/ccoup/function_ccoup_parse_file.c:86`), so it probably does. Both cases deserve a sentence in the proposal and in `DETAILS.md`.

- **Criterion 15 asks for the marker in the reason.** An error like a missing `}` can be reported further down, outside the changed declaration (`DETAILS.md:284-285`). By the rule under "Saved", that line has the file instead of the marker. The criterion should allow for this.
