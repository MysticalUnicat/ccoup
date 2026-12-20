# Save a view from the command line

From the design note `CCOUP_command_save` (number 2, version 1). The note is in `docs/`,
which is not in git, so what matters of it is repeated here.

## Problem

`ccoup query` prints a view without a mount, but saving one needs a mount, and a program
that writes the file in place. Scripts and models often run where there is no FUSE. They
also get only an error number back: which files changed is not told at all, and why a save
was refused has to be looked up in `/query/failed/<id>/reason`.

Without a mount nothing remembers a view, so its id is `00000000` and there is no way to
tell whether its files have changed since.

## Proposal

    ccoup save <project> [<file>] [-D<name>[=<value>]...]

Reads a view from `<file>`, or from standard input, and saves it by the same rules as the
mount. Options can be anywhere after the name of the command, as for the others.

### Content ids

A view printed without a mount gets a **content id** instead of `00000000`: 8 hexadecimal
digits of a hash of

- the query,
- the `-D` options in use, which can come from the cache,
- the path and `ccoup_file_state` of each file the view was made from, in order, and
- the marker and text of each block, and the `// ccoup unparsed` lines.

The last is needed because what an unmanaged file declares can depend on headers that are
not files of the view. Without it, a changed `#if` could add a target to a view without
changing its id, and a save would then delete it, as it is not in the text. `// ccoup error`
lines are left out: only the process that saved the code knows them.

Printing the view again from unchanged files gives the same id.

`ccoup_file_state` is what a mount already uses to see changes. The note says inode, size
and times instead; that would refuse a save after a `touch` or a `git checkout` that
changed nothing, and differ from the mount.

The first line ends with a hash of the query, instead of `not mounted, so it cannot be saved)`:

    // ccoup view 1a2b3c4d: depends_on vec_push (2 declarations), not mounted 9e01f7aa

That is for renaming as the `README.md` explains it, by replacing a name everywhere in its
`depends_on` view, which changes the query in the first line too. A mount doesn't mind, as it
finds the view by its id. Here the view has to be made again from its query. So if the hash
doesn't fit the query in the line, Ccoup looks for the name that does: among the names of
declarations, constants and modules, and for `prefix` among the beginnings of those names. That
comes before anything else is done with the query. Some are not found, and the save is refused
then: a prefix in other case than the names it matches; a name that is gone, as when the same
rename is saved twice; and while mounted, a name in unmanaged code that only exists with the `-D`
options of the mount.

The hash is read as the last word of the whole line, however long, since a name like `mounted` can be replaced too.

### Saving without a mount

The view is made again from its query. If that gives the same id, it is treated as read with
it, and saved. If not, the save is refused as stale (`ESTALE`). The reason says that the files,
the declarations in the view or the `-D` options have changed, as it can't tell which; or that
no name fits the hash, because the first line was changed or the name is gone.

- A save that changes what the view shows makes it stale, so it has to be printed again for
  the next change. In a mount, a view can be saved again and again.
- It is stricter than a mount in another way: a new declaration that belongs in the view makes
  it stale.
- The project directory is locked (`flock`) before the cache is opened and until the files are
  written, so that two `ccoup save` can't both pass the check. This doesn't keep out `promote`,
  editors, or a mount that starts meanwhile.
- The cache is opened with `CCOUP_DB_QUERY`, which takes over the `-D` options it was made with,
  as for `query`.
- An id from a mount that is gone is refused as stale too. Its first line has no hash, so the
  query is taken as it is.

Once the view is made and has its content id, it can be put among the remembered views of this
process (`ccoup_keep_view`) and saved with `ccoup_save_view`, which doesn't change then.

### Saving with a mount

The command writes the text into the mount, since only the mount knows its views. The mount
finds a view by its first line, not by the path written to, so the command always uses the
same path, `/query/prefix/_.c`, opened with `O_TRUNC`. Nothing from the text becomes part of a
path. The result is read from the mount. `-D` options are ignored, as for `query`. If writing
fails and `yours.c` in `/query/failed/<id>/` is not the text that was sent, the reason there is an
old one, and the error itself is printed. Once a mount is found, the command never saves
directly instead.

For that, the mount gets a read-only file `/query/saved/<id>/report`, with what the last
successful save of that view did, for as long as the view is remembered. The note doesn't say
how the command learns this from a mount.

**A view printed without a mount can't be saved in a mount.** The command knows one by the hash in its first line, and refuses it without writing to the mount. It finds
the query as above, also after a rename, and prints that view from the mount, which can be saved.
A program that writes such a view into the mount itself is refused as now ("read too long ago,
or before mounting").

The note allows it. But everyone who prints the same view gets the same id, while a mount
counts on each reader having one: the second of two people to save would silently undo what
the first did, and a program that writes a file in pieces would lose the rest. Avoiding that
costs more than printing a view again after mounting.

### Input

Before anything else, the command checks that the text has the first line of a view. If not, also
if it is empty, it is refused. Without a mount, it also checks that the query names a view, with
`ccoup_virtual_kind` on the path made from it, as `ccoup_cmd_query` does. So a made-up query like
`depends_on ../../x` leads nowhere. This is done after looking for the query by its hash.

### Unmanaged files with a syntax error

Decided by the user after the first version of this was built: Ccoup neither shows nor saves an
unmanaged file in which its parser (MIR) finds a syntax error. This holds for a mount too,
also when a program writes a view itself.

Without this, a syntax error hides undeclared names in the rest of the file, and a save looks
right although its code is not.

**Shown.** A view has no declarations of a file that can't be parsed. Now it has those that the
parser recognised, before and after the error. The `// ccoup unparsed <file>` line stays as it
is: for files that contain the name that the query is about. This is done for views only: the
code that finds declarations is shared with `promote`, whose output must not change.

**Saved.** A save after which an unmanaged file that it changes would have a syntax error is
refused as a whole (`EINVAL`). Now it is saved.

- The file is checked before anything is written, as it would be after the save, with everything
  else that the save changes, such as a typedef in a managed header.
- The reason has a line for each error: `<marker>: line <n>: <message>` if it is in a declaration
  that the save changes, with the marker as it is in the text that was saved, and
  `<file>: line <n>: <message>` if it is anywhere else in the file or in a header, as after
  removing a typedef that other code needs. The line is that in the file as it would be. `<file>` is
  where the error is, so the header if it is in one, relative to the project if it is inside, and
  never a path in a temporary copy.
- This is done only if a save changes unmanaged files, and only for those.
- It is checked in a temporary copy of the project with the changes in it, as `promote` does. But
  `ccoup_try_changes` points `ccoup_root_fd` to the copy for a while. In a mount, other programs
  could then lose files in it. So here the copy is passed on explicitly, and
  `ccoup_root_fd` never changes in a mount.
- The check has to find the same headers as the file does in the project, other than those that the
  save removes. So the copy also has links to everything else in the project directory, not only
  `src` and `include`. If a header still isn't found that the save doesn't remove, as with a
  relative path that leads out of the project, the file is parsed in its own place with its new text
  (`options.text`). That only misses other changes of the same save.
- The views are filtered before declarations are picked (`ccoup_render_view`). A refused save doesn't
  change the view that the mount remembers, nor its line numbers.

**An `#include` that isn't found** is not a syntax error, and doesn't make a save refused. Renaming
a managed declaration everywhere has to work also if unmanaged code includes its header by hand.
That `#include` stays as it is, as now, and has to be changed in the file. Until then the parser
can't check the file at all, so a syntax error in it is not noticed. Each save that changes such a
file therefore has an `error` line, `error <file>: line <n>: ...`, with the header that wasn't
found, and that the file was not checked. A new view doesn't show such a file, so this only happens
in the save that takes the header away and, in a mount, in later ones of the same view.

What follows from this:

- Valid C that MIR doesn't know, and files that are only valid where they are included, such as a
  header that needs a typedef from elsewhere, can't be seen or changed in views. Change the
  file itself. Of the 77 unmanaged files of Ccoup itself, that is 18, all in MIR: code for other
  processors, and parts of other files.
- An error in a header that a file includes, also one of another library, counts as one in the file.
  So does one that is only there because a `-D` option is missing.
- Replacing the name of an unmanaged typedef everywhere is refused if a hand-written prototype or a
  macro in the same file uses it, since views don't show those. Now it is saved, and they are
  repaired afterwards. `README.md` and `DETAILS.md` say so where they explain renaming.
- If `foo` uses something in a file that is left out, and the file doesn't contain `foo`, the view
  `with_dep foo` lacks it and doesn't say so. That can happen now too, but less often.
- Managed code with a syntax error is still shown and saved. Each declaration has its own file, so
  the error hides nothing else.
- `promote` doesn't change. It refuses such files already, with its own reason.

### Output

One line for each file, as `ccoup promote` prints them, including files where only
`#include` lines changed. Each file is listed once, and only if its text is different from before
the save:

    changed src/demo/function_vec_push.c
    new include/demo/function_vec_pop.h
    deleted src/demo/function_vec_take.c

(The note has `removed`; `promote` says `deleted`.) The plan of a save also has files that stay
the same, such as a header whose prototype didn't change, so printing the plan as `promote`
does is not enough. In a mount, a save that brings back a removed declaration writes files
twice (`ccoup_restore_removed`, then the rest); the report covers both.

Then one for each error in the declarations that were changed, which are saved anyway:

    error demo function vec_push: line 4: ...
    error unmanaged function um.c:1-um.c:1: line 1: nothing declares nope

For managed code, these are syntax errors and undeclared names. For unmanaged code, they are
undeclared names, also if they were there before the save, and an `#include` that isn't found,
see above. Undeclared names in declarations that the save didn't change are not told.

| | stdout | stderr | status |
|---|---|---|---|
| saved, with or without errors in the code | the report | | 0 |
| nothing to change | | | 0 |
| input that is not a view | | why | 1 |
| refused | | the reasons | 1 |
| refused as stale | the view as it is now, with its new id, if its query is found | the reasons | 1 |
| called wrongly, or `<file>` can't be read | | why | 2 |

For an id that a mount has forgotten, the view printed is that of the query in the first line, which is
not the original one if a name was replaced there. Whenever a view is printed, stderr says which
query it is.

If a mount saved the view but its report can't be read, stderr says so and the status is 0.

A refused save changes nothing. So if a write to a view in a mount fails, for example because the
text is over 64 MB, closing the file doesn't save the part that was received, as it does now.
(There is one exception in a mount, as now: a save that brings back a removed declaration and is
then refused. That is fixed in `save-preview`, not here.)

Without a mount, the `error` lines are the only notice of errors: the next `ccoup query` doesn't
show them, as a mount does.

### Documentation

`README.md`, `DETAILS.md`, and the comment and usage message in `function_main.c`. What they
say about views that can't be saved without a mount is no longer true, nor what they say about
errors in unmanaged code (`README.md` at "Code with errors is saved", `DETAILS.md` at "unparsed",
in "Saving a view" and in "From the command line"). They also say when a view
has to be printed again, and where errors are shown.

## Acceptance criteria

1. Without a mount, `ccoup query` gives a first line with an id that is not `00000000`,
   ending `not mounted ` and 8 hexadecimal digits. Doing it again gives the same id, also after
   a `touch` of its files, and without the cache.
2. The id is different after a change to the code of a file in the view, for another query,
   and with other `-D` options. It is also different when a header outside the view, included
   by an unmanaged file, changes which declarations are in it. Saving the old text then
   deletes nothing.
3. Without a mount, a view from `ccoup query`, changed and given to `ccoup save` as a file or
   on standard input, changes the project as the same save in a mount does. Compare whole
   projects for: a changed body, a new declaration, a rename in the code only, a rename by
   replacing the name everywhere in the `depends_on` view, first line included, the same for a
   constant of an enum, a move to
   another module, a target removed from its `depends_on` view, and unmanaged code.
4. The report has exactly the files that are different afterwards, each with the right one
   of `changed`, `new` and `deleted`. A changed body of a function doesn't list its header. In a
   mount, bringing back a removed declaration lists its files. Saving an unchanged view prints nothing.
5. Managed code with a syntax error or an undeclared name, and unmanaged code with an undeclared
   name, is saved, with an `error` line that names its marker, and status 0. In unmanaged code,
   an undeclared name is told each time its declaration is changed, and one in a declaration
   that is not changed is not told. Correct code gets no `error` line.
6. After a file of the view has changed, `save` exits with 1, changes no file, and prints the
   current view. That view can be changed and saved. A content id that was refused as stale
   works again when the files are put back.
7. Saving a view with a changed body twice: the second is refused as stale. So is an id from a
   mount that is gone. Saving the same rename twice: the second is refused, and the reason says
   that the name may be gone.
8. Other refusals exit with 1, the reason on stderr, nothing on stdout, and no file changed: two
   definitions below one marker, text that is not a view, empty input, and a first line with
   an unknown query type, no name, or `../` in the name (without a mount). A missing `<file>` exits with 2.
9. With the project mounted, 3 to 8 hold for views that `ccoup query` printed from the mount,
   except that the second save in 7 succeeds and changes nothing, as in a mount now.
10. With the project mounted, a view that was printed before is refused and changes nothing. The
    view that `save` then prints can be changed and saved. If the name was replaced everywhere in
    the text, first line included, the view that is printed is still that of the old name.
    For an id that the mount has forgotten, the reason names the query of the view printed.
11. `-D` options from the cache are used: a view made with `-DEXTRA`, then printed and saved
    without options, is not stale.
12. `/query/saved` is listed in `/query`, and `/query/saved/<id>/report` can't be written.
    The tests that check that list (`tests/query.sh`, `tests/cache.sh`, `tests/paths.sh`)
    and the old first line (`tests/cache.sh`) change with this. `tests/run.sh` (`bad.c`) and
    the parts of `tests/save.sh` about syntax errors in unmanaged code change with 14 and 15.
13. Of several saves that change the same body in different ways from one printed view at
    the same time, without a mount, exactly one succeeds.
14. A view has no declarations of an unmanaged file with a syntax error, neither those before the
    error nor those after it, but has its `// ccoup unparsed` line. After the file is repaired,
    they are back.
15. A save that puts a syntax error in an unmanaged file is refused, with and without a mount, and
    also by writing to the mount: status 1 (`EINVAL` when writing), a reason with the marker, line
    and message (or the file, if the parser finds the error below the declaration), and no file changed, also not by correct changes in the same save. (For a save
    that also brings back a removed declaration, see "Output".) The same view with the error
    repaired is saved.
16. A save that removes an unmanaged typedef which the rest of its file needs is refused, and the
    reason names the file. A save that changes a managed typedef, and unmanaged code that is
    only right with that change, is not refused.
17. Renaming a managed function everywhere works also if unmanaged code that uses it includes its
    header by hand (`tests/remove.sh` has this case). The report then has an `error` line
    for that file, and no other.
18. `ccoup promote` gives the same output as before for a project that has an unmanaged file with a
    syntax error.
19. Files that are created in the mount while views with unmanaged code are saved there are in
    the project afterwards.
20. An unmanaged file that includes a header elsewhere in the project (`../../x.h`), or outside it by
    a relative path, is checked like others: correct code gets no `error` line, an undeclared name
    gets one, and a syntax error is refused.

## Not included

- `base.c` for a three-way merge without a mount. The current view is printed instead.
- Saving a view in a mount that was printed without one.
- Saving a diff. `ccoup query`, `patch` and `ccoup save` together do that.
- Checking a save without doing it: proposal `save-preview`.
- A list of the files that could not be parsed, with their errors, such as `/query/errors`. That
  is for another proposal. Until then, `ccoup decls <project> <file>` can be used on a file.
- Unmanaged files that a save doesn't change, but that no longer parse because of it, for example
  because they include a header that it changed. They are no longer shown then.

## Open questions

None that stop this. It should be merged before `save-preview`, which builds on it. With
`detail-levels`, a view's settings have to go into its content id; whichever of the two is
merged last does that.
