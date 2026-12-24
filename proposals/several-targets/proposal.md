# Queries with several targets

## Problem

A query is about one name. To read up on a few related declarations takes one query for each, and
to change them in one save, they have to be cut out of a larger view. `IDEAS.md` has this from
adding `promote --all`: 18 queries in a row, and six functions cut out of the view of everything
with `awk`.

`IDEAS.md` suggests a new kind of query for exactly the names given. That is not needed if the
present ones take several names: with `uses=marker`, `with_dep` shows its targets in full and one
line for each thing they use. For `ccoup_find_cause` that is 65 lines, 6 of them markers.

## Proposal

`prefix`, `with_dep`, `depends_on` and `related_to` take one or more names:

    ccoup query . with_dep ccoup_can_promote ccoup_find_cause --uses=marker
    cat /tmp/soup/query/uses=marker/with_dep/ccoup_can_promote,ccoup_find_cause.c

The view has what the queries for each of the names would have, each declaration once, in the order
that views have now. Everything with one of the names is a target, for the settings too: if a target
uses another, it is still shown at the level of `targets` if that is the more detailed one.

### Names

- In paths and in the first line, names are separated by commas, without spaces:
  `// ccoup view 1a2b3c4d: with_dep vec_push,vec_grow; uses=marker (5 declarations)`. A comma cannot
  be in a C name, needs no quotes in a shell, and lets `sed 's/\bfoo\b/bar/g'` rename in it.
- `ccoup query` takes them as separate words, or with commas, or both. It joins them with commas, so
  the view is the same.
- The order is kept as given, and only matters for the first line. A name given twice counts once,
  and is left out of the first line the second time.
  In the mount, a path with a name twice does not exist, so that each view has one spelling per order.
- An empty name, as in `foo,,bar` or `foo,`, is no query: no path in the mount, and status 2.
- `module` still takes one name, and `src` none.
- All names together have to fit in a file name, as one does now: with the query type, 255 bytes.
  `ccoup query` has the same limit without a mount, and then says that there are too many names, with
  status 2.

### Names that nothing has

With one name, a view without declarations tells that there is nothing. Among several, a misspelled
one would not be noticed. So a view of several names has a line for each that nothing has:

    // ccoup missing vec_psuh

For `prefix`, that is a prefix that nothing starts with. The line comes after the first line of the
view, in the order of the names. Like `// ccoup unparsed`, it means nothing in a save, and can be left
out. A file with errors that contains any of the names is `unparsed`, as now; a name can have both
lines. Views of one name stay as they are, byte for byte.

### Saving

- **Leaving a target out does nothing** if a `depends_on` view has several names. With one name it
  removes the declaration, as now. Otherwise, cutting a view of six functions down to the one that
  was changed, and saving that, would delete the other five. To remove a declaration, use its own view.
- **Renaming by changing the name in the code** works as now, for any number of declarations.
- **Renaming by replacing a name everywhere**, markers and first line included, works in `depends_on`
  views of several names, also for more than one name in the same save. The first line tells which
  became which: a target whose marker is gone was renamed if the first line has another name in the
  place of its name, and there is a marker of the same module and type with that name. Its uses in the
  view are what the text says, as now.
- If the marker of a target is gone and the first line still has its name, nothing is renamed. A new
  marker is then a new declaration, and the target stays. With one name, that is a rename, as now.
- If the first line has another number of names than the view, the save is refused, if the view is a
  `depends_on` view of several names.
- When a save in a mount has renamed a target, the names that the next save is compared with are the
  new ones, so the text can be saved again, and the name can be changed back.

### Without a mount

The first line ends with a hash of the query without its settings, to find the query again after its
name was replaced. A view of several names has one hash for each, of the query type and that name,
separated by commas:

    // ccoup view 1a2b3c4d: depends_on vec_push,vec_grow (3 declarations), not mounted 9e01f7aa,51c2d0be

Each name is found by itself, as the only one is now. So any number can be renamed at once without
trying combinations, and a view of one name has the same hash as now. If the number of names and
hashes differ, the save is refused with the reason that is now given for a query that does not fit.

### Code

- `ccoup_query_types` stays. `ccoup_virtual_kind()` and `ccoup_view_path()` check the list of names;
  the query in `struct ccoup_view` stays one string.
- One new function gives the next name of a query, and is what picks, saves and hashes use.
- `ccoup_pick_nodes()` calls `ccoup_pick_targets()` for each name, then
  `ccoup_pick_dependencies()` and `ccoup_pick_users()` once: they already work on all targets. So the
  project is read once, whatever the number of names.
- `ccoup_is_view_target()` compares with each name. `ccoup_save_edits()` and
  `ccoup_find_moved()` get the names of the new first line, for the rules above.
- `ccoup_read_query_hash()`, `ccoup_find_query()` and `ccoup_new_content_view()` handle a list of
  hashes. `ccoup_fit_query()` stays, for one name.

### Documentation

`README.md` and `DETAILS.md`: the lists of queries, the example above, saving, and the first line
without a mount. The comment and usage message in `function_main.c`. In `IDEAS.md`, "Views of several
exact names" becomes done.

## Acceptance criteria

1. For each of `with_dep`, `depends_on`, `related_to` and `prefix`, the declarations in a view of two
   names are those of the views of each, without duplicates, also if one target uses the other.
   This holds with an unmanaged target and with the name of a constant.
2. `with_dep a b --uses=marker` shows `a` and `b` in full, also if `a` uses `b`, and everything else
   as markers.
3. `ccoup query` gives the same text for `a b` and `a,b`, and for `a b a` as for `a b`. The path
   `a,b.c` in a mount gives that text, apart from the first line, and its first line has the same query.
4. `a,,b`, `a,`, `,a`, and `a,a` do not exist as paths. On the command line, the first three exit with
   2, and so does a list that is too long, with a message that says so. `module a b` and `src a` exit
   with 2.
5. A view of two names where nothing has one of them has one `// ccoup missing <name>` line, for
   `prefix` too. Saving the view with and without that line gives no error and changes nothing.
6. The output of every query with one name is the same as before, byte for byte (`tests/plain.sh`).
7. Changes to two targets in one save are both written, with and without a mount.
8. In a `depends_on` view of two names, a save without one target's block, or without either, changes
   no file; with a change in the other, only that is written. With one name, leaving it out still
   removes it (`tests/remove.sh` unchanged).
9. Replacing one name everywhere in a `depends_on` view of two or three names renames its files, the
   uses in the view, and nothing else, with and without a mount. The same for two names at once, of
   the same type and module, and when the blocks of the other targets are left out.
10. A new declaration in a `depends_on` view of two names, while one target's block is left out, is
    added, and the target stays.
11. After a rename as in 9 in a mount, the same text can be saved again and changes nothing, and
    replacing the new name by the old one everywhere renames it back.
12. In a `depends_on` view of two names, a first line with one name or three makes the save refused,
    with a reason, and changes nothing.
13. `save --check` prints for 7 to 12 what the save then does or why it is refused.
14. A refused save of a view of two names in a mount has a `current.c` with the same query.

## Not included

- Names of different query types in one view, such as the users of `a` and what `b` uses.
- A level that hides `users` or `uses` altogether. A marker is one line, and tells who else is
  concerned.
- Choosing one of several declarations with the same name in different namespaces or modules.
- `// ccoup missing` in views of one name.
- Removing several declarations in one save.

## Open questions

1. Should leaving a target out of a `depends_on` view of several names do nothing, or remove it as
   with one name? Proposed: nothing. The other way is the same rule for every number of names, but
   cutting a view down before saving then deletes code.
2. Is `// ccoup missing <name>` wanted, or is it enough that the declaration is not there?
   Proposed: have it, as a misspelled name is easy to miss among several.
