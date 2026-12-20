Verdict: change

Summary: The design fits the code, and most of it (content ids, `ccoup save`, the report) is already built that way. The unbuilt part, unmanaged files with a syntax error, needs one correction: a copy made the way `promote` makes it can lack headers the file really has, and the check would then be skipped. I only read the code and ran nothing.

(Paths are under `/home/unicat/ccoup/.claude/worktrees/command-save/`; `F` = `src/ccoup/function_ccoup_`.)

Must fix:

- **Say that the check must find the same headers as the project does, other than those the save removes** (proposal lines 137-146).
  - The proposal allows "a copy that is passed on explicitly". The existing copy has only `src` and `include` (`F_try_changes.h:41-47`, using `F_link_tree.h`). An unmanaged file can also include a project file outside those, such as `#include "../../ext.h"`. `tests/includes.sh:111-121` covers that form for managed code.
  - In such a copy, that header isn't found. MIR stops at the first file it can't open (`src/unmanaged/mir/c2mir/c2mir.c:2323-2326`). By the new exception, the save would then go through unchecked, with an `error` line about a header that exists. That breaks criteria 5 and 15, and no criterion would notice.
  - The alternative, "parsing with the plan", isn't available yet. `options.text` replaces only the main file (`F_parse_file.c:39`), and MIR opens headers itself (`c2mir.c:2535-2541`, `2577-2614`). It needs a new hook in the bundled MIR that also hides deleted files.
  - The proposal should choose one. If it is the copy, link the other entries of the project root too, and say what happens to includes that lead outside the project.
  - Add a criterion: an unmanaged file that includes `../../x.h` is checked as usual. Correct code gets no `error` line, and a syntax error is refused.

Consider:

- **Where to filter views.** Do it in `F_render_view.h`, between `ccoup_load_graph` and `ccoup_pick_nodes` (lines 23-25), and keep the nameless node that stands for the file. `promote` and the search by hash then stay as they are. Filtering after picking would still show what a hidden target uses (`F_pick_dependencies.h:12-16`).
- **Markers in the reasons.** Today the line numbers of changed blocks are only updated after writing, by `ccoup_move_view` (`F_move_view.h:17-33`, called at `F_save_edits.h:117`). The check now comes before that, and a refused save must not change the remembered view. So the new line ranges have to be worked out separately.
- **Errors in headers.** `ccoup_tidy_errors` leaves those lines as MIR wrote them (`F_tidy_errors.h:21-25`), so they can contain `/proc/self/fd/...` or the path of a temporary copy. Say whether `<file>` in the reason is the header or the file that includes it, and make the path relative to the project. The same goes for the `error` line about a header that isn't found, if the `#include` is itself in a header.
- **Code that is no longer needed.** `F_check_edits.h:55-65` works out whether a syntax error is new by blanking the changed code. Once syntax errors are refused, that goes, together with `ccoup_blank_lines`, which nothing else uses. The line that drops everything after a missing header (`:39-41`) must become the new `error` line.
- **Locking.** No new lock is needed. The check would run under `ccoup_query_lock`, as the parsing after a save does now (`F_save_view.h:28-41`). Other views wait for it, so check each changed file only once.
- **Testability.** All 19 criteria can be automated in the style of the existing shell tests. Two are weaker, because they depend on timing: a pass of 13 doesn't prove that the lock was needed, and a pass of 19 doesn't prove that no file can end up in the copy. For 19, create many files during repeated saves, and review that `ccoup_root_fd` is never changed in a mount.
