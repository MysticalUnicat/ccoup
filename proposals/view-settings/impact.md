Verdict: go

Summary: Both stated problems are real, and the step is additive: the old paths, the saved data and the mount command line stay as they are. The cost is two existing tests and a few documented statements that have to change with it. I read the code but ran nothing.

Must fix: none

Consider:
- **Two existing tests contradict criterion 4.** `tests/query.sh:58` and `tests/cache.sh:86` compare the whole listing of `/query` with `depends_on failed prefix related_to with_dep`. The change is intended, but the proposal should name both, so that updating them counts as part of the change and not as a regression. The implementer can't edit tests in this workflow (`.claude/agents/wf-test-author.md:8`).
- **`DETAILS.md` has statements to correct, not just paths to add.** Lines 103-104 say the views in `/query` are not listed, which will be untrue for `module/` and `src.c`. Line 210 says the module can be left out of a marker "in `/src/<module>.c`", which will also hold for `/query/module/<module>.c`.
- **Walking `/query` gets more expensive.** `getattr` builds the whole view to get its size (`src/ccoup/function_ccoup_fuse_getattr.h:53-60`). So `ls -l /query` will render the whole project, and `ls -l /query/module` every module. A recursive `grep` of the mount will find managed code in two more places. `/` and `/src` already behave this way, so it is acceptable, but worth a sentence in the proposal.
- **Criterion 6 should say "not mounted" for `query`.** When the project is mounted, `query` prints the mount's view and the given `-D` is not used (`src/ccoup/function_ccoup_cmd_query.h:32-37`). "The option has its effect in each place" can therefore only be tested without a mount.
- **The `./<name>` rule applies to more than the project.** For `decls`, `deps` and `includes`, a file argument that starts with `-` is accepted today as the fourth word (`src/ccoup/function_main.c:73,78`) and will become an option. Say that `./` is needed there too.

Checked, no problem found:
- `ccoup query -DX . src` does fail today, because words are found by position (`src/ccoup/function_main.c:70-78,105`).
- Saving rules and `current.c` depend on the stored query, not the path (`src/ccoup/function_ccoup_full_marker.h:33`, `src/ccoup/function_ccoup_read_failed.h:34-36`). If the new paths give the same query, criteria 2 and 3 follow.
- The warning about adding settings to `query` is right: `src/ccoup/function_ccoup_is_view_target.h:7` and `src/ccoup/function_ccoup_full_marker.h:34` take the rest of the string as a name.
- The Kakoune hook and its root detection already match both new paths (`tools/ccoup.kak:20,43`).

On open question 1: the smaller alternative is to fix only the option order now, and add the paths together with the first setting, since until then they duplicate `/src`. The proposed step is small enough that either is fine. I could not check the design note or `docs/ccoup.md`, as they are not in git.
