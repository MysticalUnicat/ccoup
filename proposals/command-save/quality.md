Verdict: go

Summary: The design fits the code. Without a mount, the view is made again and goes through the existing `ccoup_save_view`; with one, the mount stays the only owner of its views. The added lock and the new `/query/saved` file are both needed. This is from reading the code; nothing was run.

(Paths are under `/home/unicat/ccoup/.claude/worktrees/command-save/`; `F` = `src/ccoup/function_ccoup_`.)

Must fix: none

Consider:

- **How to tell that a reason is new.** In a mount, the command prints the error itself if there is no new reason in `/query/failed`. Comparing the reason's text from before and after isn't enough: the same bad save made twice gives the same reason, and the second would print only an error number. Comparing `/query/failed/<id>/yours.c` with the text that was sent is safer, as `F_refuse_save.h:28-29` stores both together.
- **Finding a name by its hash while mounted.** The command does this in its own process, where it can't use the cache (the mount locks it, `F_open_db.h:71-73`) and doesn't know the mount's `-D` options. A name in unmanaged code that only exists with those options isn't found, so the save is refused without printing a view. That is safe, but belongs with the two limits already listed. Trying managed names first also avoids parsing unmanaged files in most cases.
- **Constants.** `ccoup_pick_targets` looks up constants separately from the named declarations (`F_pick_targets.h:13-20`). The search by hash may therefore need more than the names in the graph. Adding a rename of an enum constant to criterion 3 would check this.
- **Length of the first line.** `F_read_view_id.h:9` copies it into `NAME_MAX + 64` bytes, which can cut off the hash after a very long name. Read the hash from the whole line, or make the buffer larger.
- **What changes in the save code.** `ccoup_save_view` can keep its lookup, but the report still has to be collected in `F_save_edits.h` and `F_restore_removed.h` and kept with the view. Those functions shouldn't print, since the mount runs them too.
- **Testability.** All 13 criteria can be checked by automated tests in the style of the existing shell tests. Criterion 13 checks the outcome, but a pass doesn't prove that the lock was needed in that run. No criterion covers a mount's forgotten id whose name was replaced, where the reason has to say which query is shown; a short test would do.
