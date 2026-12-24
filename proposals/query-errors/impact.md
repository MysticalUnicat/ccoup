Verdict: go
Summary: The problem is real, and the change only adds to the project: no saved data, view text, command output or `-D` handling changes. I read the code and ran nothing, so the timings, the "18 files" and the sample output are unchecked. The only existing behaviour that changes is the listing of `/query`.

The main claims hold in the code:
- `// ccoup error` lines only come from errors remembered by this mount, while the file is unchanged (`src/ccoup/function_ccoup_append_errors.h:13-16`).
- `ccoup_check_code()` does what is said, including the second parse without types (`src/ccoup/function_ccoup_check_code.h:26-32`). That second parse has the same syntax-only mode and `-D` options as the one that decides `unparsed` (`src/ccoup/function_ccoup_cached_decls.c:36-44`), so criterion 8 is sound for readable files.
- `ccoup_message_place()` reads the column and drops it (`src/ccoup/function_ccoup_message_place.h:16-26`). With no planned files it falls through to showing the project path.
- The `NAME_MAX` buffers are at `function_ccoup_fuse_getattr.h:33`, `function_ccoup_fuse_open.h:24` and `function_ccoup_fuse_readdir.h:32`, all in `src/ccoup/`.
- A smaller change, such as only pointing to `ccoup decls`, would not solve the `-D` mismatch.

Must fix: none

Consider:
- Say which files "Ccoup reads" exactly. In `src/unmanaged/` it skips names that start with `.` and does not follow symlinks (`src/ccoup/function_ccoup_list_unmanaged.h:25-29`), while managed files come from a glob that does (`src/ccoup/function_ccoup_list_managed.h:18-19`). "Everything in `src/unmanaged/`" is broader than that. Using the same rules, regular files only, also avoids opening something like a FIFO with the query lock held.
- Name two more places in the documentation section. `DETAILS.md:213-214` lists what settings directories do not have, and needs `errors`. `README.md:72-75` says what happens to files with errors and is where a reader would look for this. `DETAILS.md:312-316` could point to it too.
- The exact `/query` listing is tested in `tests/cache.sh:87`, `tests/levels.sh:374`, `tests/paths.sh:46`, `tests/query.sh:58` and `tests/plain.expected:1534`. All five need updating under criterion 10.
- Say what reading gives when the source file exists but cannot be read. An error from `open` is better than an empty file, which means "no errors". Such an unmanaged file is also called `unparsed`, as any nonzero result counts (`src/ccoup/function_ccoup_scan_unmanaged_file.h:17-18`), so criterion 8 needs that exception.
- For an errors file that is already open, `getattr` could give the length of the text in its handle instead of parsing again. That saves lock time on large files such as `c2mir.c`.
