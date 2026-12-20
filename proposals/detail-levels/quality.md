Verdict: go

Summary: The design fits the existing code. It adds no new locks or shared state beyond the settings kept with each view, and its saving rules cover the places that would otherwise delete or move code that is not shown in full. Every acceptance criterion can be checked by an automated test. I read the code only; nothing was run.

Must fix: none

Consider:

All paths are below `/home/unicat/ccoup/.claude/worktrees/detail-levels/`.

- **Reuse what is there.**
  - `ccoup_signature` already makes prototypes and `extern` declarations (`src/ccoup/function_ccoup_signature.h:14`). It leaves out the comment, and it puts `extern` in front of `static` globals (line 24), so both need handling. Saving uses it to make headers (`src/ccoup/function_ccoup_compose_header.h:28,42`), so handle them outside it or keep its current results.
  - `ccoup_comment_line` ignores a comment that starts on line 1 (`src/ccoup/function_ccoup_comment_line.h:43`). It doesn't work on managed text whose hidden lines were already removed.
- **Roles need more than `is_picked`.** A node only records `is_target` and `is_picked` (`include/ccoup/struct_ccoup_node.h:12-13`), so uses and users have to be recorded separately in `src/ccoup/function_ccoup_pick_dependencies.h:25-27` and `function_ccoup_pick_users.h:54-57`. Shared unmanaged lines are rendered from the first picked node only (`function_ccoup_render_view.h:36-40`), so the roles have to be combined before that.
- **Keep settings parsing in one place.** The mount paths, the command line and the first line of a forgotten view all need the same table of keys and values. `ccoup_virtual_kind` has several callers that only want the kind of path, so a separate step that takes the settings off the path would keep that change small.
- **Test for criterion 9.** Save the expected output from a build of `main`. Otherwise the test only compares the new code with itself.
- **Test for criterion 17.** The pattern is a Kakoune regex inside `tools/ccoup.kak`. The test should read it from that file rather than repeat it, and the shell's regex tool has to support `\w`.
- **Layout.** Criterion 11 has one line that is much longer than the rest of the file (line 176).
