# Find out what a save would do

From the design note `CCOUP_save_preview` (number 3, version 1). The note is in `docs/`,
which is not in git, so what matters of it is repeated here.

It builds on `command-save` (`ccoup save`, its report, content ids, `/query/saved/<id>/report`,
the check of unmanaged code) and `detail-levels` (settings and levels in views), which are both
in `main`.

## Problem

Saving a view can rename and delete files, and change `#include` lines elsewhere. Whether it
is refused, and which errors the code has, is only known after doing it. Trying a change
means undoing it.

## Proposal

    ccoup save --check <project> [<file>] [-D<name>[=<value>]...]

plans the save, prints what it would do, and stops. In a mount, the same is done by writing
the view to `/query/check/<id>.c`, with the id of its first line; the report is then in
`/query/checked/<id>/report`.

### The report

The same lines as that of a save, in the same order:

    changed <path>
    new <path>
    deleted <path>
    error <marker>: <message>
    error <file>: line <n>: <message>

(the last for unmanaged code, as `ccoup save` gives it: names that nothing declares, and
`#include` lines that are not found), and for managed files that the save does not edit itself, but whose `#include` lines it would
change, whether or not they are in the view:

    error <path>: <message>

such as callers that still use the old name of a function. Errors those files have already
are left out. If the save would be refused, the report is only its reasons, with `refused `
before each line. That includes everything that refuses a real save: a stale view, blocks that
are not full and were changed, settings in the first line that don't exist, and a syntax error
that the save would leave in an unmanaged file.

While planning, `ccoup_refresh_includes` already works out the errors of those files, as
they would be, and throws them away. Files that have any are looked at once more as they are
now, and `ccoup_new_errors` leaves out what was there; a file that is not on disk had none. So no temporary copy of the project
is made, as the note suggests and `promote` does.

**A report without `error` lines does not mean that nothing breaks.** It is silent about these
cases, which `DETAILS.md` has to list:

- users of a declaration that keeps its name, such as a function with other parameters or a
  struct without a member: a save doesn't look at them
- managed files that include a header Ccoup doesn't know, such as `<fuse3/fuse.h>`: names that
  are declared nowhere are not reported for those
- unmanaged files that the save does not change, also when it changes a header they include,
  as `ccoup save` doesn't check those either

`ccoup save --check` prints the report to stdout, and exits with 0 if the view would be
saved, 1 if it would be refused, and 2 if called wrongly. Unlike the reasons of a real save,
which go to stderr, `refused` lines are part of the report.

One function makes the `changed`, `new` and `deleted` lines, for this, `ccoup save` and
`ccoup promote`. For `promote` that means that files that stay the same are no longer listed,
also in the example in `DETAILS.md` if it has any.

Text that is not a view gives a `refused` line too, from the command itself.

### Nothing changes

A check changes no file, and not the view either: it can be checked again, and then saved.
It doesn't add to `/query/failed`.

Now, `ccoup_save_edits` plans and writes in one go, and `ccoup_restore_removed` writes files
*before* the rest is planned, to bring back a declaration that an earlier save of the view
removed. So:

- Planning is separated from writing, and from updating the view and the remembered errors.
- `ccoup_check_levels` still comes first, before anything is restored, as now.
- What is restored goes into a change list of its own, the **base**. Everything that planning
  reads from the project is read through it: a file in the base has the text it has there.
  Planning reads files in `ccoup_identify`, `ccoup_plan_managed`, `ccoup_compose_header`,
  `ccoup_plan_removal`, `ccoup_plan_unmanaged` and `ccoup_refresh_includes`, and looks whether
  they exist in `ccoup_start_edit`, `ccoup_is_taken` and `ccoup_find_bare_header`. Names are
  looked up in `ccoup_find_managed`, `ccoup_include_path`, `ccoup_old_includes` and
  `ccoup_add_enums`, and `ccoup_refresh_includes` lists the files to look at from the disk. The
  check of unmanaged code, `ccoup_check_unmanaged`, gives the parser the planned files through
  its hook; it gets the base with the plan on top. This list may not be complete; the rule counts.
- What is written in the end is the base with the plan on top of it, in one go. The report
  compares that with the disk. If a file is looked at for both, the last result counts.

Real saves do the same, so a check can't differ from them. That also fixes a fault: a save
that restores a declaration and is then refused leaves the restored files behind, although
a refused save should change nothing.

Without a mount, a check takes the lock of `command-save` on the project directory too, so
that it doesn't see a save half done. Like `ccoup save`, it makes the view again from its first
line, with the settings there, and compares content ids.

### In the mount

- `/query/check` and `/query/checked` are listed in `/query`, and not in settings directories,
  which don't have `failed` or `saved` either. Views with settings are checked there too, by id.
- `/query/check/<id>.c` exists for views that are remembered with their text, so not for what
  is only kept for a refused save. It can only be written; reading it gives nothing.
- Closing it runs the check. That succeeds also when the save would be refused, since that is
  an answer. If the first line has another id than the path, it fails with `EINVAL`.
- While a view is being written, `ccoup_fuse_write` looks whether it is stale, and if so fails
  and adds to `/query/failed`. It must not do that here.
- `/query/checked/<id>/report` is read-only, and has the last check of a view, for as long as the
  view is remembered.
- `ccoup save --check` uses these if the project is mounted. If `/query/check/<id>.c` does not
  exist, because the view is forgotten or was printed without the mount, the command itself
  reports that as `refused`, with the reason that a save gives. It makes the path from the id
  only after reading that as 8 hexadecimal digits.
- Two checks of the same view at the same time can read each other's report. So the command holds
  the lock on the project directory from writing the text until it has read the report.

### Documentation

`README.md`, `DETAILS.md`, and the comment and usage message in `function_main.c`. They also say
that a check doesn't print the current view when the text is stale, as a save does: `ccoup query`
gives it.

`tools/ccoup.kak` changes too: its `BufWritePost` hook matches `query/(\w+=\w+/)*(\w+/[^/]+|src)\.c`,
which `query/check/<id>.c` fits, so a check written from Kakoune would show the reason of an
earlier refused save. The hook leaves out `query/check/`.

## Acceptance criteria

1. For each kind of save (a changed body, a new declaration, a rename, a move to another
   module, a removed target, unmanaged code, unmanaged code with a name that nothing declares,
   a rename of a managed header that unmanaged code includes by hand): `--check` prints the same
   `changed`, `new`, `deleted` and `error` lines as the `ccoup save` that follows, and exits with 0.
2. A check leaves every file of the project as it was, with the same times, and no other
   files next to them. The cache is not counted.
3. The same text can be checked twice with the same result, and then saved.
4. Renaming a function only in its own block gives an `error <path>` line for each managed
   caller that still uses the old name: one in the same view, with its block unchanged, and
   one that is not in the view. An error that a caller had before is not reported.
5. Code with an error gives an `error <marker>` line and status 0.
6. A save that would be refused gives only `refused` lines with the reasons that `ccoup save`
   gives, and status 1. This includes a stale view, an id that is not known, a syntax error in
   unmanaged code, a changed block that is not full, and a setting that doesn't exist.
7. In a mount: remove a target by saving its `depends_on` view, then check the old text of the
   view. The report has the files as `new`, and they are not there after the check.
   Saving it then brings them back. The same when the text also changes or renames the
   declaration that is brought back (renamed in the code, with the marker as it was), when an enum
   is brought back and a user of its constants changes, and when the same save renames something
   that it uses.
8. 1 to 6 hold with and without a mount, and for views with `users=signature`.
9. Writing a view to `/query/check/<id>.c` gives the report in `/query/checked/<id>/report`.
   It adds nothing to `/query/failed`, also for a stale view of more than 4096 bytes, and
   closing succeeds then. A first line with another id makes closing fail.
10. `ls /query` has `check` and `checked`, and a settings directory has neither; the tests that
    check those lists change with this.
11. `--check` can be anywhere after `save`. Other commands refuse it with status 2.
12. A real save that would bring back a removed declaration, but is refused for another
    reason, changes no file. Now it does.
13. `ccoup promote` doesn't list a file that stays the same.
14. The hook in `tools/ccoup.kak` doesn't match `query/check/<id>.c`, and still matches the
    paths of views with none, one and two settings.
15. The check of unmanaged code sees what a restore in the same save brings back: a view that
    brings back a removed managed typedef and changes unmanaged code that uses it gives no
    `error` line for it, checked and saved.

## Not included

- Finding the breakage listed above that a save doesn't look at either. `ccoup_try_changes`
  could, by parsing a copy of the project, but takes much longer.
- Showing the new text of files; only their names are in the report.

## Open questions

None.
