Verdict: go
Summary: The problem is real and the change is additive: views without settings, their paths and the project's files stay as they are. The risks to existing code when saving, renaming and recovering a refused save are covered by rules and by criteria that can be tested. I read the proposal and the code only; nothing was run.

(Paths below are relative to /home/unicat/ccoup/.claude/worktrees/detail-levels.)

What is affected:
- **Interfaces:** new paths below `/query`, new `--<key>=<value>` options for `query`, and a longer first line and markers, only when settings are used. Today such options are refused (`src/ccoup/function_main.c:83-104`) and such paths don't exist, so no valid use changes. `tests/options.sh:111-129` and `tests/paths.sh:55-56` use `users=full` as a setting that doesn't exist; the proposal says those tests change.
- **Deleting by leaving out:** the proposal names the three places that could delete or move a block that is not full, and they match the code: `src/ccoup/function_ccoup_save_edits.h:71-82`, `src/ccoup/function_ccoup_end_block.h:23` and `src/ccoup/function_ccoup_find_moved.h:16-28`. Criterion 12 tests them.
- **Refused saves:** settings of forgotten views, the limits in `src/ccoup/function_ccoup_read_view_id.h:9-22`, and the hook in `tools/ccoup.kak:43` are all covered. The 240-character name in criterion 14 fits the limit on paths (`src/ccoup/function_ccoup_virtual_kind.h:60`).
- **Documented renaming:** replacing a name everywhere in `depends_on` (`README.md:50-52`) needs users in full. The proposal says so and has it documented.

A smaller change would not do: settings without levels would have nothing to set.

Must fix: none

Consider:
- **Code with errors:** say whether a function with an error only in its body is shown as it is, or as its prototype. The text says "if its signature can't be found: code with errors". But `ccoup_signature` works on the text before the body and would usually still find it (`src/ccoup/function_ccoup_signature.h:14-28`). Showing the prototype saves more. For criterion 4, test code whose signature itself can't be found.
