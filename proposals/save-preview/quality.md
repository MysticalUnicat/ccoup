Verdict: go
Summary: The design fits the code. Planning already works on a `ccoup_change_list` that lookups consult, and the faults it names are real: `ccoup_restore_removed` writes before the rest is planned, and it changes the view early. The "base" layer is the only large piece of work, and the proposal states it as a rule, not as a list of functions, which is the right call. Every acceptance criterion can be checked by an automated test.

Must fix: none

Consider:
- **Where the base lives.** Most lookups already go through `ccoup_change_find`, via `ccoup_file_present` and `include_list.plan`:
  - src/ccoup/function_ccoup_change_find.h:7
  - src/ccoup/function_ccoup_file_present.h:13
  - include/ccoup/struct_ccoup_include_list.h:11

  So a fallback pointer from the plan to the base, read in `ccoup_change_find`, plus one read helper to replace the bare `ccoup_read_file(..., ccoup_root_fd, ...)` calls, would leave most signatures unchanged. Three call sites use the plan in a way that breaks such a fallback, so whichever way it is built, they need handling:
  - `ccoup_plan_managed` frees and rebuilds `plan` partway through (src/ccoup/function_ccoup_plan_managed.h:57). Freeing it must not free the base.
  - `ccoup_refresh_includes` treats "found in plan" as "this save edits it, skip" (src/ccoup/function_ccoup_refresh_includes.h:30). A file in the base must be read with its base text, not skipped. Otherwise the last case of criterion 7 (a save that renames something a restored file uses) breaks.
  - `ccoup_plan_files` walks only `plan->v` (src/ccoup/function_ccoup_plan_files.h:18). The unmanaged check needs the base and the plan merged, as the proposal says.
- **The error lines in the report.** "The same lines as that of a save" plus "Real saves do the same" implies that `ccoup save` and `/query/saved/<id>/report` also gain the `error <path>:` lines from `ccoup_refresh_includes`. Say so explicitly, and list it in DETAILS.md as a change to `ccoup save`. Criterion 1 compares the two reports and only means something if it is true.
- **Reports are made before writing.** `ccoup_append_report` (src/ccoup/function_ccoup_append_report.h:12) reads the disk after writing. The shared changed/new/deleted function has to compare the merged plan with the disk before anything is written, for saves too. `promote` prints from `is_old` (src/ccoup/function_ccoup_promote.h:56), so it needs the same reordering.
- **The mount handle needs to know it is a check.** `ccoup_save_handle` passes only `h->b` to `ccoup_save_view` (src/ccoup/function_ccoup_save_handle.h:9). The handle needs a mode and the id from the path, for the `EINVAL` check and to skip the stale check in `ccoup_fuse_write` (src/ccoup/function_ccoup_fuse_write.h:33). `ccoup_save_view` must also skip `ccoup_refuse_save` and leave `v->failed` and `v->reason` alone on a check (src/ccoup/function_ccoup_save_view.h:49).
- **The view is updated too early today.** `ccoup_restore_removed` frees `b->removed` and calls `ccoup_add_file(v, ...)` before planning finishes (src/ccoup/function_ccoup_restore_removed.h:64-73). "Separated from updating the view" has to cover this, or criterion 3 (check twice, then save) fails.
- **Exit status for internal errors.** Exit 1 means "would be refused", but a mount that is gone, ENOMEM or an I/O error during a check is neither refused nor a wrong call. Say whether that is a `refused` line with status 1 or something else.
- **Criterion 11.** In mount mode, `-` arguments are passed to FUSE (src/ccoup/function_main.c:105). Say whether `ccoup <proj> <mnt> --check` counts as "another command" that must exit with 2.
- **The lock in a mount.** The lock from `command-save` is a `flock` that only `ccoup_save_unmounted` takes (src/ccoup/function_ccoup_save_unmounted.h:31). In a mount it would serialise CLI checks against each other only, not against editors that write `/query/check/<id>.c` directly. That fits what the proposal claims; say it in DETAILS.md.
- **Criterion 14.** tests/kak.sh uses Python `re` against the Kakoune hook (tools/ccoup.kak:43), so a negative lookahead for `query/check/` would work in both. The test also needs a "must not match" list.
- **Listing `/query/check`.** Say what `readdir` of `/query/check` lists, if anything.
