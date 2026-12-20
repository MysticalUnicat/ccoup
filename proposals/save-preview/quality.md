Verdict: go

Summary: The design fits how saving already works: one planner for checks and real saves, stopping before the write, with restored files in a base change list that all planning reads go through. I found nothing that would make a result wrong or leave a criterion undecidable. I read the proposals and the code, and ran nothing; `command-save` is not built yet, so I judged it from its proposal.

Must fix: none

Consider (proposal: `/home/unicat/ccoup/.claude/worktrees/save-preview/proposals/save-preview/proposal.md`; code paths are in `/home/unicat/ccoup/.claude/worktrees/save-preview/src/ccoup/`):

- **Reuse.** Most parts exist: `ccoup_change_list`, `ccoup_new_errors`, the report loop in `function_ccoup_promote.h:47-57`, and the errors that `function_ccoup_refresh_includes.h:42,52` works out and frees. The base is the main added complexity. It is needed, because `function_ccoup_restore_removed.h:56` writes before the rest is planned. It adds no global state or new lock, and using it for real saves also fixes the fault in criterion 12.
- **Say what "as they are now" means for a restored file** (lines 43-45). It is not on disk, so reading it for its earlier errors would give `ENOENT`. This happens when a declaration is brought back unchanged while the same save renames something it uses, which criterion 7 covers. Treating a missing file as having no earlier errors would do.
- **Say whether "remembered" includes entries without text** (line 97). `function_ccoup_refuse_save.h:15-25` makes an entry for an unknown id after a refused save, and `function_ccoup_save_view.h:35` treats one without text as unknown. If `/query/check/<id>.c` exists only for views with text, the command always handles unknown ids itself. Either choice gives the same `refused` line.
- **Parallel checks of one view in a mount share a report.** Two `ccoup save --check` with the same id, for example on copies of one printed view, could read each other's result. Either document that a view should be checked by one process at a time, or let the command hold the project `flock` from writing the text until it has read the report.
- **Update the `promote` example in `DETAILS.md`** (from line 151) if files that stay the same are no longer listed and that changes its output. A check in `tests/promote.sh` that an unchanged file is not listed would cover the new behaviour, which has no criterion now.
- **Tests.** All 12 criteria can be checked by shell tests like those in `tests/`. For criterion 2, compare inode, mtime and ctime as well as checksums, and leave out `.ccoup-cache.db`. For the last case of criterion 7, the declaration brought back has to use something that is in its own `depends_on` view, such as two functions that call each other.
