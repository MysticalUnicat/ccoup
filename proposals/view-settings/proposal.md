# View settings, step 1: paths and options

From the design note `CCOUP_view_settings` (number 4, version 1). The note is in `docs/`,
which is not in git, so what matters of it is repeated here.

## Problem

Views are going to need settings, such as how much of each declaration to show. The note
defines one way to give them, as `<key>=<value>`:

- in the mount, as directories: `/query/users=signature/depends_on/vec_push.c`
- on the command line: `ccoup query --users=signature . depends_on vec_push`
- in the first line of a view: `// ccoup view 1a2b3c4d: depends_on vec_push; users=signature (5 declarations)`

It defines no settings itself; the first ones come with `CCOUP_detail_levels`. Nothing of
it is implemented, and two things are in the way:

1. `module` and `src` views exist only as `/src/<module>.c` and `/src.c`. Settings
   directories go below `/query`, so those views need paths there.
2. Options are only understood after all other words. `ccoup query -DX . src` fails,
   because `main` (`src/ccoup/function_main.c`) finds the words by their position.

## Proposal

Do what can be used and tested before any setting exists. Leave the rest for the change
that adds the first setting, since until then no setting is valid and that code could
never run.

### Paths

Add two views to the mount:

| Path | Same view as |
|---|---|
| `/query/module/<module>.c` | `/src/<module>.c` |
| `/query/src.c` | `/src.c` |

"Same" means the same query in the first line, the same text, and the same rules when
saving. The old paths stay. `ls /query` lists `module` and `src.c` too, and
`ls /query/module` lists a view for each module, as `ls /src` does: unlike names, there
are only so many. A module that does not exist has no view (`ENOENT`).

Finding the size of a view makes the whole view, so `ls -l /query` and tools that walk the
mount, like `grep -r`, will take longer. `/src.c` and `/src/<module>.c` have that cost
already.

A path in `/query` with a setting does not exist, as now.

### Options

For `query`, `promote`, `decls`, `deps` and `includes`, options may be given anywhere after
the name of the command. Every word that starts with `-` is an option; the others keep
their order. These are the same:

    ccoup query . depends_on vec_push -DX
    ccoup query -DX . depends_on vec_push

`-D<name>[=<value>]` is still the only option. Any other, such as
`--users=signature`, makes the command exit with 2 and change nothing. For `query`, an
option that looks like a setting (`--<key>=<value>`) gets a message that names the key,
since a misspelled setting that was ignored would silently give the whole view.

A project or file whose name starts with `-` is given as `./<name>`. Mounting, with or without
`new`, is unchanged: it passes unknown options to FUSE.

### Documentation

`README.md` and `DETAILS.md` describe the new paths and where options can be, as do the
comment and the usage message in `function_main.c`. `DETAILS.md` now says that views in
`/query` are not listed, and that a marker can leave out its module in
`/src/<module>.c`; both need correcting.

## Acceptance criteria

1. `/query/module/demo.c` and `/src/demo.c` have the same text, apart from the id; so do
   `/query/src.c` and `/src.c`.
2. A change saved through `/query/module/demo.c` or `/query/src.c` is written to the
   project. In `/query/module/demo.c`, a new declaration whose marker has no module goes to
   `demo`, also when the project has other modules.
3. After a refused save of `/query/module/demo.c`, `current.c` in `/query/failed/<id>/` is
   the view of module `demo`.
4. `ls /query` lists `depends_on`, `failed`, `module`, `prefix`, `related_to`, `src.c` and
   `with_dep`. `ls /query/module` lists `<module>.c` for every module and nothing else.
   `tests/query.sh` and `tests/cache.sh` check the old list, and change with this.
5. `/query/module/none.c`, `/query/users=full/src.c` and
   `/query/users=full/depends_on/vec_push.c` do not exist.
6. `query`, `promote`, `decls`, `deps` and `includes` give the same output and status with a
   `-D` option before the project, between the other words, and at the end. The option
   has its effect in each place. For `query`, test this unmounted and without
   `.ccoup-cache.db`: a mount and the cache each use the options they were made with.
7. `ccoup query . depends_on vec_push --users=full` exits with 2, prints no view, and names
   `users` in its message, wherever the option is. The other commands exit with 2 for an
   unknown option, and `promote` then changes no files.
8. Too few or too many words exit with 2, as now. Mounting with `-D` and with FUSE
   options works as before.

## Not included

These are for the change that adds the first setting:

- the table of keys, values and defaults, and checking settings against it
- settings directories, in any order, and `--<key>=<value>` with an effect
- settings in the first line of a view, in key order and without defaults
- keeping a view's settings for saving and for `current.c`

That change should keep settings apart from `query` in `struct ccoup_view`.
`ccoup_is_view_target` and `ccoup_full_marker` take the rest of that string as a name, so
adding `; users=full` to it would break renaming and new declarations.

## Open questions

1. **Is a first step what you want?** The other choice is one larger change with
   `CCOUP_detail_levels`, which gives views real settings at once. Recommended: this step
   first, as it is useful alone and makes the other change smaller.
2. **The specification is not in git.** Chapters 5.2 and 8.1 of `docs/ccoup.md` need this
   change too, but work in a worktree can't reach them. Recommended: put `docs/` in git
   separately; until then, update them by hand after merging.
