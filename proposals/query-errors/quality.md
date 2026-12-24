Verdict: go
Summary: The design fits the code. The parse, the path display, the query lock and the own-request guard all exist already, and it adds no new shared state or lock. All 13 criteria can be automated in the existing shell tests. I read the code but ran nothing, so the proposal's timings and example output are unchecked.
Must fix: none
Consider:
All paths are under `/home/unicat/ccoup/.claude/worktrees/query-errors/`.

1. **Keep the `NAME_MAX` limit for views when the `rest` buffers grow.**
   - `ccoup_virtual_kind()` uses `size` as the limit on view queries too (`src/ccoup/function_ccoup_virtual_kind.h:33`, `:113`). If `getattr` and `open` just pass a `PATH_MAX` buffer (`function_ccoup_fuse_getattr.h:33`, `function_ccoup_fuse_open.h:24`), views that don't exist now start to exist, such as `prefix/<253 characters>.c`.
   - Those could be read but not saved, because `ccoup_read_view_id()` refuses queries over `NAME_MAX` (`function_ccoup_read_view_id.h:28`).
   - The proposal should say the larger limit is only for errors paths, and test that an over-long view name still does not exist.
   - `ccoup_is_virtual()` and `ccoup_is_view_path()` can keep their small buffers: anything below `/query/` is virtual whatever its kind (`function_ccoup_is_virtual.h:12-13`).

2. **Say exactly which files exist.** "Each `.c` and `.h` file that Ccoup reads: `src/<module>/*`" is ambiguous.
   - The managed scan skips files without a namespace prefix, and forward declarations (`function_ccoup_scan_dir.h:31-36`). Does `src/demo/notes.c` or `include/demo/function_x.h` get an errors file?
   - The unmanaged scan skips dot names and symlinks (`function_ccoup_list_unmanaged.h:25-29`). Criterion 9 could cover those.
   - `ccoup_is_module()` can be reused for the module part.

3. **State the limits of "nothing declares".**
   - `ccoup_check_code()` only gets names written in the file itself (`function_ccoup_on_reference.h:14` within that file, the `ref_everywhere` test).
   - MIR's "undeclared identifier" error comes from the context check (`src/unmanaged/mir/c2mir/c2mir.c:9029`), which the second, syntax-only parse skips (`function_ccoup_check_code.h:27-32`).
   - So an undeclared variable used in an included header gives an empty errors file, although a compiler would fail. One sentence in the documentation is enough.

4. **Extend criterion 5 with an undeclared variable, and with a type error plus an undeclared name in one file.** Both go through the second parse. The criterion now only tests a call, which MIR accepts on the first parse.

5. **Choose between messages and names by the return code, not by whether `messages` is empty.** MIR can print macro messages without counting an error (`c2mir.c:14542`, `:14571`). `ccoup_check_unmanaged()` already does it this way (`function_ccoup_check_unmanaged.h:39`, `:65`).

6. **Criterion 8 has an exception.** A view says `unparsed` for any nonzero result, including a file that cannot be read (`function_ccoup_scan_unmanaged_file.h`, the `bad` result of `ccoup_cached_decls()`). Reading its errors file would then presumably fail with that error instead of giving a line. Limit the criterion to readable files, or say what such a file gives.

7. **`text = NULL` may be simpler than reading the file first.** `ccoup_parse_file()` then reads the file itself and returns read errors (`function_ccoup_parse_file.c:39`). The two parses could see different text if the file changes between them, so reading once is also defensible.

8. **Tests with the exact `/query` list, for criterion 10:** `tests/cache.sh:87`, `tests/levels.sh:374`, `tests/paths.sh:46`, `tests/query.sh:58` and `tests/plain.expected:1534`.
