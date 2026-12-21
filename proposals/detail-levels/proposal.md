# Choose how much of each declaration a view shows

From the design notes `CCOUP_detail_levels` (number 5) and the part of
`CCOUP_view_settings` (number 4) that was left for the first real setting. The notes are in
`docs/`, which is not in git, so what matters of them is repeated here. The first part of
view settings is done: see `proposals/view-settings/proposal.md`. So is saving from the
command line, which this builds on: see `proposals/command-save/proposal.md`.

## Problem

Most questions about code are answered by *which* declarations are involved and *how they
are called*, not by their bodies. A `depends_on` view of a much used function has every
caller in full: 478 lines for `ccoup_buf_add` in Ccoup itself, of which about 20 matter. For
a model that reads views, the rest is waste.

## Proposal

### Roles and levels

Each block of a view has one or more roles:

| Role | Blocks |
|---|---|
| target | in `with_dep`, `depends_on` and `related_to`, what has the name asked for; in `prefix`, `module` and `src`, every block |
| use | what a target uses |
| user | what uses a target |

and is shown at one of these levels. With more than one role, the most detailed one counts. A
use within a block gives no role, such as a recursive function, a struct with a pointer to its
own type, or `typedef struct s {...} t;`, where `t` uses `s`. Unmanaged lines with more than one
declaration are one block, which has the other roles of all of them that the query picked.

The name of a constant makes its enum a target, for levels too. Leaving that enum out of
`depends_on/<constant>.c` still deletes nothing, as now.

| Level | Text |
|---|---|
| `full` | as now |
| `signature` | the comment above the declaration, if `full` shows it, and its signature |
| `marker` | none, only the marker line |

| Declaration | Signature |
|---|---|
| function | its prototype, ending in `;` |
| global | its `extern` declaration; for a static one, its declaration without the value |
| struct, union | `struct <name>;`, `union <name>;` |
| enum, typedef | as it is |

A block is shown as it is, but still marked `signature`, if its signature can't be found: code
with errors before its body or value, and unmanaged lines that hold more than one declaration.
An error inside a body doesn't matter. Code with errors can only be managed here, since views
leave out unmanaged files with a syntax error.

Unmanaged blocks in full don't have the comment above them, so they don't at this level either.

(The note leaves out the comments in an enum, and splits unmanaged lines with more than one
declaration. Both are more work than they save.)

### Settings

| Key | Sets | Values | Default |
|---|---|---|---|
| `targets` | targets | `full`, `signature`, `marker` | `full` |
| `uses` | uses | same | `full` |
| `users` | users | same | `full` |
| `detail` | `uses` and `users`, unless given themselves | same | `full` |

In the mount they are directories below `/query`, in any order; on the command line,
options:

    cat /query/users=signature/depends_on/vec_push.c
    cat /query/targets=signature/src.c
    ccoup query . depends_on vec_push --users=signature

A settings directory has the query types, `module` and `src.c`, but not `failed` or `saved`. Settings
directories are not listed. With an unknown key or value, or a key given twice, the path
does not exist (`ENOENT`), and the command exits with 2 and says what is wrong. A setting for
a role that a query doesn't have is allowed, and changes nothing but the first line.

The first line has the settings that are not the default, in key order, with `detail`
replaced by what it stands for:

    // ccoup view 1a2b3c4d: depends_on vec_push; users=signature (5 declarations)
    // ccoup view 1a2b3c4e: related_to vec_push; users=signature; uses=marker (5 declarations)

Key order is `targets`, `users`, `uses`. `ccoup query` without a mount has to take the paths below
`/query` for `module` and `src` too, as `/src` has no settings.

Without settings, every view stays exactly as it is now.

### In the view

A block that is not full has its level after its marker:

    // ccoup demo function main signature
    int main(void);

    // ccoup demo global vec_pushes marker

`// ccoup error` lines are only shown in full blocks.

`signature` and `marker` can be names too. So the marker of a managed block is first tried as it
is, and only then as one with a level: `// ccoup demo function signature` is a function with
that name. The marker of an unmanaged block always ends in a line number, so what follows that
is a level.

### Saving

Only full blocks can be changed. The others may stay in the text or be left out. A save is
refused if the text of such a block is different, or its marker is there with another level
or none, or if a full or new block has a level. This is checked before anything is written,
also before `ccoup_restore_removed` brings back what an earlier save removed.

**A block that is not full is never changed, moved, renamed or deleted by a save.** Three
places would do that now when it is left out:

- `ccoup_save_edits` deletes a target of a `depends_on` view that is missing.
- `ccoup_end_block` drops blocks without text, so a target at level `marker` looks missing even
  if its marker is there.
- `ccoup_find_moved` takes a new block for one that is missing: for a target of the same type,
  or for any block with the same type and name in another module.

So such a block is never the `old` of an edit, and never a target for a save. A new declaration
that has its name and module is refused as one that exists already.

**Renaming everywhere needs `users=full`.** Replacing a name everywhere in its `depends_on`
view also renames its uses, but with `users=signature` the bodies that use it are not there.
The target is then renamed and its users are not, as when only its own block is changed. If the
name is in a signature, the save is refused, and the reason says to use a view with
`users=full`. The documentation says this where it explains renaming.

A view is still stale when any of its files has changed, also one that is not shown in full.

Settings are kept in `struct ccoup_view` apart from `query`: `ccoup_is_view_target` and
`ccoup_full_marker` take the rest of `query` as a name. `current.c` in `/query/failed/<id>/`
is made with the settings of the view.

Changing the settings in the first line has no effect for a view that is remembered. For one
that is not, the first line is all there is, so its settings are read from there, for
`current.c`; unknown ones are left out. `ccoup_read_view_id` now takes everything before ` (` as
the query, which would make the settings part of the name. It also refuses a query longer than
`NAME_MAX`, and cuts the line off at `NAME_MAX + 64` bytes; there has to be room for the settings.
`ccoup save` and `ccoup_print_current` read the first line with it too.

### Without a mount

`ccoup save` makes a view printed without a mount again from its first line, and compares
content ids. So:

- The **content id** covers the settings: what it hashes starts with the query and its settings
  as the first line has them, not with the query alone. The same query with other settings has
  another id.
- `ccoup save` reads the settings from the first line, with the same table of keys and values as
  paths and options, and makes the view with them. An unknown key or value, or a key given
  twice, is refused (status 1) with a reason that names it. Changing a setting there makes the
  view stale, as its id no longer fits.
- The **hash at the end of the line** stays a hash of the query alone. `ccoup_find_query` looks
  for the name in the query without its settings, so a rename by replacing the name everywhere
  still finds it. A name that is also a key or value, such as `signature`, then changes the
  settings too; such a save is refused as above, and the reason says that the first line has an
  unknown setting. The view is not printed again then.
- A view that `ccoup save` prints instead of saving, because it is stale or was printed before
  mounting, has the same settings: in a mount it is read from the path with them
  (`ccoup_view_path`).

In a mount, `ccoup save` works as now, as the mount knows the settings of its views.

### Documentation

`README.md`, `DETAILS.md`, and the comment and usage message in `function_main.c`.

`tools/ccoup.kak` changes too: its hook that shows refused saves matches `query/\w+/[^/]+`, which
is not the path of a view with settings.

## Acceptance criteria

1. `users=signature` in a `depends_on` view shows the target in full, and each user as its
   comment and prototype, with ` signature` after the marker.
2. `uses`, `users` and `targets` each change only their own role, in `with_dep`, `depends_on`
   and `related_to`. A block with two roles has the more detailed level. With
   `targets=signature`, a recursive unmanaged function is not shown in full. Unmanaged lines that
   define a struct and a typedef of it have the level of the target if one of them is it, unless
   something outside those lines gives them another role.
3. `targets=signature` applies to every block of `prefix`, `module` and `src` views.
4. `signature` gives what the table says for a function, static function, global with a
   value, struct, enum and typedef, managed and unmanaged; for an unmanaged static global and
   union; and for managed code with an error in its body and in its signature. A managed one
   has its comment.
5. `marker` shows only marker lines, and the number of declarations is the same.
6. `detail=marker` is the same view as `uses=marker` with `users=marker`, also in its first
   line. `detail=marker` with `users=full` has only `uses=marker`.
7. Two settings in either order, in the path or on the command line, give the same view. One
   that is the default is not in the first line. With two, it is `; users=signature; uses=marker (`.
8. Unknown keys and values and repeated keys: no such path in the mount; status 2 and a
   message that names the key on the command line. Other commands than `query` refuse
   settings.
9. A view without settings is the same as before, apart from its id: compare with the output of
   the build before this change. The existing tests
   pass without changes, other than those in `tests/options.sh` and `tests/paths.sh` that use
   `users=full` as an example of a setting that does not exist.
10. A change to a full block is saved from a view with settings. The other blocks may be in
    the text or left out, and their files do not change, other than `#include` lines.
11. Changing a block that is not full, or its level, or giving a level to a full or new block, is
    refused, and nothing is saved, also when the same text brings back a removed target. A
    function called `signature` can be viewed and saved.
12. In `depends_on` views with `targets=signature` and with `targets=marker`, saving the view
    as it is, or without the target, deletes nothing. Nor does leaving out the target and adding
    a new function to the same module: both are there afterwards. With `users=signature`, leaving
    out `demo function foo` and adding `lib_1 function foo` doesn't move or delete the first.
    All of this also with an unmanaged target, where it applies.
13. In a view with `users=signature`, leaving out the full target still deletes it, and
    renaming it still renames it.
14. After a refused save, `current.c` has the same settings in its first line and the same
    levels. The same for a view that is forgotten, or was read before mounting again, and for
    a name of 240 characters in a `depends_on` view with all three settings at `signature`.
15. A settings directory lists the query types, `module` and `src.c`, and not `failed` or
    `saved`; `ls /query` is as before.
16. `ccoup query` gives the same view, apart from its first line, with and without a mount,
    also for `module` and `src` with settings.
17. The pattern in `tools/ccoup.kak` matches the paths of views with none, one and two settings.
18. Without a mount, 10 to 13 hold for views with settings printed by `ccoup query` and saved
    with `ccoup save`, including a rename by replacing the name everywhere, first line included.
19. Without a mount, the same view with other settings has another content id. A view whose
    settings were changed in its first line is refused as stale; one with an unknown or repeated
    setting there is refused with status 1 and a reason that names it, and no file changes. So is
    a rename of a function called `signature` in a view with `users=signature`.
20. The view that `ccoup save` prints when it refuses a stale view, or one printed before
    mounting, has the settings of the view that was given, in its first line and levels.

## Not included

- A limit on the size of a view, and following uses further than one step.
- Members of a struct in its signature.
- Saving when only files that are not shown in full have changed.

## Open questions

1. **One change or two?** The settings and the levels could be separate, but the first alone
   would have nothing to set, as with `view-settings`. Recommended: one.
2. `save-preview` also changes how `ccoup_save_edits` and `ccoup_restore_removed` plan and
   write. Whichever of the two is merged second adapts to the other; the rule here that blocks
   which are not full are checked before anything is written holds either way.
