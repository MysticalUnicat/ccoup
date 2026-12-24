Verdict: change

Summary: The design fits. Picking already works on any set of targets, nothing in the project does this yet, and the extra first-line rules are justified by not deleting code by accident. The rename rules leave two cases undefined that could leave stale declarations without a word, and the Code section misses some places that must change. I read the code and ran nothing.

Must fix:

1. **Define renames onto a name that is already in the view.**
   - "Renaming by replacing" (proposal.md:59-63) promises several renames in one save. With `a`->`b` and `b`->`c` at once, the first line is `b,c`. Marker `a` is gone and marker `b` exists, so by the rule `a` became `b`.
   - But `function_ccoup_save_edits.h:64` matches marker `b` to the old block `b` first, and `function_ccoup_find_moved.h` is only asked about markers the view did not have. Old `b` is then not gone, so `c` counts as new.
   - Result: `a` stays as a stale copy, and no error is given.
   - Simplest rule: refuse the save, with a reason, if a target's marker is gone and its new name is a marker that the view already had. Add a criterion for it, also with `--check`.

2. **Say what ties a target block to its place in the first line, and when the kept names change** (proposal.md:68-69).
   - After a rename in the code only, the marker stays `a` but the block's `name` becomes the new one (`function_ccoup_move_view.h:40-41`). Comparing `b->name` with the query would then miss a later replace-everywhere.
   - One name can also be several declarations, such as `struct vec` and function `vec`. If only one of them is renamed, replacing the single name in the query loses the other.
   - Suggestion: keep the position of the name in `struct ccoup_view_block`, and compare the name in the marker. Change the kept query only for a rename that came through the first line.
   - Add criteria for a code-only rename followed by a replace-everywhere, and for a name with two declarations of which one block was cut out.

3. **Add the missing places to "Code"** (proposal.md:83-94).
   - `function_ccoup_split_view.h:54-57` refuses `// ccoup missing x` as "means nothing".
   - `function_ccoup_end_block.h:26` refuses code only below no marker or `unparsed`. It needs `missing` too, or code whose own marker was deleted is taken as a block called `missing x`. Add that to criterion 5.
   - `is_target` now means "leaving it out removes it" (`struct_ccoup_view_block.h:12`), and is used both for removal (`function_ccoup_save_edits.h:88`) and for renames (`function_ccoup_find_moved.h:27`). With several names only the second may apply.
   - The hash is a `char[9]` in `function_ccoup_cmd_save.h:27`, and `function_ccoup_read_query_hash.h:15` wants exactly 8 digits after a space. A list can have over 100 hashes, so the buffer and the callers `ccoup_save_unmounted()` and `ccoup_refuse_unmounted()` are affected.
   - `function_main.c:134` accepts exactly one name, so the argument count and the joining of names change there, not only its comment and usage message.

4. **Define "nothing has" by what the view shows.** For `prefix`, `function_ccoup_pick_nodes.h:28` also picks unmanaged enumerators, but `function_ccoup_render_view.h:38` skips them. A prefix that only matches such constants would show nothing and have no `missing` line. Either count only what is shown, or say that this case is accepted.

Consider:

- `ccoup_find_query()` loads the graph up to twice (`function_ccoup_find_query.h:36-50`). Called once per hash, that repeats for each replaced name. Looking for all hashes in one pass avoids it.
- `ccoup_save_edits()` does not get the first line's query, but both callers have already read it (`function_ccoup_save_view.h:32`, `function_ccoup_check_view.h:26`). Pass it on instead of reading it again.
- A rename that makes the list longer than 255 bytes is refused with "the first line is not that of a view" (`function_ccoup_read_view_id.h:28`). That is safe but misleading; a reason about the length would help.
- `ccoup_virtual_kind()` returns only `CCOUP_V_NONE` for any bad path, so "too many names" needs its own check in `ccoup_cmd_query()`.
- Say that `a a` on the command line becomes a view of one name, so leaving the declaration out of its `depends_on` view removes it.
- All 14 criteria can be checked by automated tests in the style of the present shell tests. For criterion 6 in a mount, leave out the id, which is different every time.
