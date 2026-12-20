Verdict: go

Summary: The problem is real, and planning without writing is a fitting solution that needs no temporary copy of the project. It also fixes an existing fault, where a refused save can leave restored files behind. I checked the claims against the code by reading it (nothing was run) and found nothing that would make the result wrong or a criterion undecidable.

What is affected:
- Interfaces: a new `--check` option, and new `/query/check` and `/query/checked` entries. The three tests that check the list of `/query` (`tests/query.sh`, `tests/cache.sh`, `tests/paths.sh`) have to change, as criterion 10 says.
- `promote` no longer lists files that stay the same. The proposal says so, and no line in `tests/promote.sh` that I found depends on the old output.
- Real saves go through the same changed planning, so this is the riskiest part. The rule that everything is read through the base is right, and criteria 7 and 12 test it. `tests/remove.sh` already covers the present behaviour of restoring.
- No saved data or project file format changes.
- It depends on `command-save` being merged first, and the two proposals agree on ids, reports and views printed without a mount.

Code paths below are in /home/unicat/ccoup/.claude/worktrees/save-preview/src/ccoup/.

Must fix: none

Consider:
- Say that a "remembered" view means one that has its text. After a refused save with an unknown id, `ccoup_refuse_save` keeps an entry without text under that id (function_ccoup_refuse_save.h:14-31), and `ccoup_find_view` finds it. `/query/check/<id>.c` should not exist for such an entry, or the check should give the same "read too long ago, or before mounting" reason, as function_ccoup_save_view.h:35 does.
- A real save that is refused as stale also prints the current view. Say in `DETAILS.md` that `--check` does not, since its report is only the `refused` lines, and that `ccoup query` gives the current view.
- `command-save` says that nothing from the text becomes part of a path in the mount. Here the id does. That is safe, because `ccoup_read_view_id` accepts only hexadecimal digits (function_ccoup_read_view_id.h:13), but the command should build the path only from the id read that way.
