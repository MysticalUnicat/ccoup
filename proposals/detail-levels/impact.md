Verdict: go
Summary: The problem is real, and the change only adds things: views without settings, their paths, and the files in the project stay as they are. I checked the proposal's claims about the code that saves, renames and recovers views, and all of them are accurate. I read the proposal and the code only; I ran nothing.

Must fix: none

Consider:
- **Say that the "target" role only sets the level, and does not change what gets deleted.** The proposal makes every block a target in `prefix`, `module` and `src`, and the named declaration a target in `with_dep` and `related_to`. Two things in the code depend on `is_target`:
  - `ccoup_save_edits` deletes a target that is missing from the saved text (`src/ccoup/function_ccoup_save_edits.h:78`).
  - `ccoup_find_moved` treats a target as something that can be renamed (`src/ccoup/function_ccoup_find_moved.h:25`).

  Today `is_target` is only true for the named declaration of a `depends_on` view (`src/ccoup/function_ccoup_is_view_target.h:7`). If someone set it from the new role, leaving a block out of `/query/src.c` would delete it.

  Line 134 keeps `ccoup_is_view_target` as it is, which suggests the two stay separate, but the proposal never says so. One sentence would settle it: "the target role decides levels only; leaving a block out deletes it only in `depends_on`, as now". A test that saves `targets=full` `src.c` and `with_dep` views with a block left out, and checks that nothing is deleted, would keep it that way.
- **Say outright that content ids don't change for views without settings.** With no settings, what gets hashed is the same as today (`src/ccoup/function_ccoup_new_content_view.h:30`). So the id stays the same, and a view printed without a mount before the upgrade can still be saved after it. Criterion 9 says "apart from its id", which makes it sound as if the id changes.
- **The query buffers need to grow.** `char query[NAME_MAX + 1]` appears in:
  - `function_ccoup_cmd_save.h:23`
  - `function_ccoup_save_view.h:22`
  - `function_ccoup_print_current.h:11`
  - `function_ccoup_find_query.h:18`
  - `function_ccoup_fit_query.h:10`
  - `function_ccoup_read_view_id.h:8-9`

  Criterion 14 (a 240-character name with all three settings, about 300 bytes) would fail at each of these. The proposal says "there has to be room" but never gives a size. Choosing one bound, for example the longest name plus the longest settings text, would keep all these places consistent.
- **Recovering a refused save uses the settings too.** `/query/failed/<id>/current.c` is rebuilt from `v->query` (`src/ccoup/function_ccoup_read_failed.h:34-36`). For a forgotten view, `ccoup_refuse_save` fills that in from the first line (`src/ccoup/function_ccoup_refuse_save.h:24`). Both need the settings. The proposal covers this in principle (lines 136-140, criterion 14); this is just where the work is.
- **Other paths in `tools/ccoup.kak`.** `${kak_buffile%/query/*}` on lines 20, 35 and 39 works with settings directories. The hook pattern on line 43 also misses `/query/src.c` and `/query/module/<m>.c` today, which is a gap left over from `view-settings`. Criterion 17 could include those paths as well.

Files: /home/unicat/ccoup/.claude/worktrees/detail-levels/proposals/detail-levels/proposal.md, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_save_edits.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_find_moved.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_is_view_target.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_new_content_view.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_read_view_id.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/src/ccoup/function_ccoup_read_failed.h, /home/unicat/ccoup/.claude/worktrees/detail-levels/tools/ccoup.kak
