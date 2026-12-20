Verdict: go

Summary: The problem is real. The proposal solves it with the existing rules for saving, and keeps the documented protection against overwriting somebody else's save. I found nothing that would make a save wrong. I read the code, documentation and tests, but ran nothing.

(Paths are below /home/unicat/ccoup/.claude/worktrees/command-save/.)

These claims hold in the code:
- **Lookup in a mount:** a view is found by its id, not by the path written to (`src/ccoup/function_ccoup_save_view.h:30-41`, `src/ccoup/function_ccoup_fuse_write.h:15`). So always writing to `/query/prefix/_.c` works.
- **Views printed before mounting:** their id is refused as "read too long ago, or before mounting", and stays refused. The entry kept for the refusal has no view text (`src/ccoup/function_ccoup_refuse_save.h:14-31`, `src/ccoup/function_ccoup_save_view.h:35`). `tests/write.sh:221` already covers such an id.
- **Renaming:** replacing a name everywhere also changes the first line (`README.md:50`, `tests/remove.sh:29`). The hash of the query handles that, and criterion 3 tests it.

What it affects:
- the first line of views printed without a mount
- the list of `/query`
- the new `/query/saved`
- the tests named in criterion 12

It changes neither the project's files nor the format of the cache.

Must fix: none

Consider:

- **Renamed text from before mounting.** When the mount refuses an unknown id, it takes the query for `current.c` from the edited first line (`src/ccoup/function_ccoup_refuse_save.h:24`, `src/ccoup/function_ccoup_read_failed.h:34-36`). If a name was replaced everywhere, `save` would print the view of the new name, which doesn't exist yet, so it has 0 declarations. Nothing is lost, but it isn't "the view as it is now". The command could compare the hash first, and then find the original query or print no view. Criterion 10 could include this case.
- **Order of the input checks.** Without a mount, the query is checked with `ccoup_virtual_kind`, which refuses a module that doesn't exist (`src/ccoup/function_ccoup_virtual_kind.h:26`). If a module name was replaced everywhere, that check has to come after the search for the original query. Otherwise the search among modules never runs.
- **Upper and lower case in prefixes.** Prefixes match regardless of case (`DETAILS.md:116`), so a view of `prefix VEC_` can show `vec_push`. Searching only the beginnings of names as they are written would not find `VEC_` after a replacement. The save is then refused with a reason, so this is safe, but worth a sentence.
- **Open the mount's file with `O_TRUNC`.** Without it, opening makes and remembers a view of `prefix _` (`src/ccoup/function_ccoup_fuse_open.h:40-42`), and the end of that view would stay behind a shorter text.
