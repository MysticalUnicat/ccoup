Verdict: go
Summary: The design fits the code. Views are identified by their query string, not by path, so saving, module defaults and `current.c` work for the new paths without new state, locks or error paths. Every acceptance criterion can be tested automatically in the existing shell tests. This comes from reading the code; I ran nothing.

Must fix: none

Consider (paths are under /home/unicat/ccoup/.claude/worktrees/view-settings):

1. Do not add `module` to `ccoup_query_types`.
   - That table is for directories "that have a view for every name" (src/ccoup/global_ccoup_query_types.c:4). The loop over it accepts any name (src/ccoup/function_ccoup_virtual_kind.h:51-62), so `/query/module/none.c` would exist, against criterion 5.
   - Better to reuse the `/src/<module>.c` branch, which already checks `ccoup_is_module` (function_ccoup_virtual_kind.h:19-31), for both prefixes.

2. Listing `/query/module` needs a way to recognise that directory.
   - `ccoup_virtual_kind` does not fill `rest` for `CCOUP_V_QUERY_TYPE`, so `name` is uninitialised in src/ccoup/function_ccoup_fuse_readdir.h:34-50. Use a new `ccoup_vkind` value or compare the path.
   - The module listing at function_ccoup_fuse_readdir.h:80-87 can be shared. It does not need `ccoup_query_lock`.

3. Criterion 6 can pass falsely for `query`.
   - Without `-D`, `query` adopts the options stored in the cache (src/ccoup/function_ccoup_open_db.h:58-59). If a first run stores `-DEXTRA`, a later run that wrongly drops the option still gives the right output.
   - When the project is mounted, the view comes from the mount and the command's `-D` has no effect (src/ccoup/function_ccoup_cmd_query.h:32-37).
   - So test unmounted, and delete `.ccoup-cache.db` or run with another `-D` before each position.

4. Two existing tests check the exact listing of `/query` and must change with criterion 4: tests/query.sh:58 and tests/cache.sh:86. The proposal could say so, so that this is not taken for a regression.

5. Separate options from words in one pass before the positional checks, for the five commands only.
   - `is_src`, `has_name`, `has_module` and `n` (src/ccoup/function_main.c:70-73) then become simple word counts, and the `argv[..][0] != '-'` checks go away.
   - `promote` must still refuse a type without a name, which tests/promote.sh:186 covers. Mounting should keep its own loop, since it passes unknown options to FUSE (function_main.c:84).

6. Documentation and comments that would become wrong, beyond those the proposal names:
   - DETAILS.md:103-104 says views in `/query` are not listed because one exists for every name.
   - The comments in include/ccoup/enum_ccoup_vkind.h:8 and function_ccoup_fuse_readdir.h:45.
   - tools/ccoup.kak needs no change: its hook (line 43) and its way of finding the root (lines 20, 35, 39) already handle both new paths.

7. `/query` will list views for the first time, so recursive tools such as `grep -r` or `find -size` on the mount will render and read `src.c` and every module once more. `getattr` renders the whole view to get its size (src/ccoup/function_ccoup_fuse_getattr.h:54-61). `/src` and `/src.c` already behave this way, so it is only a cost to know about.
