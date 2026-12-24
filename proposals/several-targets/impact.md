Verdict: change

Summary: The problem is real (`IDEAS.md:29-32`), and views of one name keep their output, hash and saving rules. But in a `depends_on` view of several names, some edits that rename a declaration today would silently leave the old one in place next to the new one. I read the code and ran nothing.

Must fix:
- **Decide what happens to renames that the first line does not show (proposal lines 59-65).**
  - Today, a target whose marker is gone is matched to a new marker of the same module and type, whatever the first line says (`src/ccoup/function_ccoup_find_moved.h:25-30`). If nothing matches, the old one is removed (`src/ccoup/function_ccoup_save_edits.h:86-97`).
  - The proposal drops both for several names. These edits then leave the old declaration and add a second one, while the uses in the view already have the new name:
    1. `sed 's/\bstruct vec\b/struct vector/g'`. This is a tested way to rename a struct (`tests/remove.sh:92`). It changes the marker but not the first line, which says `depends_on vec,...`.
    2. Changing marker and code by hand, but not the first line.
    3. Replacing the name everywhere and also changing the module or type in the marker. The first line shows the rename, but the rule wants the same module and type.
  - For 3, use the first line to find the old declaration even if the module or type differs, or refuse the save.
  - 1 and 2 look the same as criterion 10 (a new declaration while a target is left out), so they cannot simply be treated as renames. At least have `save` and `save --check` say that the target was kept, for example with a `kept demo struct vec` line, and document that the first line must be changed too.
  - Add acceptance criteria for all three.

Consider:
- **Smaller change:** leave renaming out of `depends_on` views of several names.
  - `IDEAS.md:29-32` asks for reading and changing several declarations, and `IDEAS.md:66` says that renaming was not needed.
  - A save whose first line has other names than the view could be refused, with "rename it in its own depends_on view" as the reason. That removes the list of hashes, matching names by position, updating names after a save, and most of criteria 9, 11 and 12.
  - Cases 1 and 2 above would still need the `kept` line. If renaming stays, the proposal should say why it is worth this.
- **Renames that make the first line too long:** `src/ccoup/function_ccoup_read_view_id.h:28` rejects a query over 255 bytes, and the save then says "the first line is not that of a view". Several names make that much more likely, so give it its own reason and a test.
- **`// ccoup missing <name>`:** recognize it only as exactly two words. If it is matched by its start, as `unparsed` is (`src/ccoup/function_ccoup_split_view.h:55`, `src/ccoup/function_ccoup_end_block.h:26`), a module called `missing` would have markers that look the same.
- **`current.c` after a rename in a mount:** it is made from `v->query` (`src/ccoup/function_ccoup_read_failed.h:36`), which `ccoup_move_view()` does not update. Say that the stored query gets the new names, and extend criterion 14 to a refused save after a successful rename.
- **Open questions:** I agree with both proposed answers. Doing nothing for a target that is left out is the safer rule, but `README.md:67-68` and `DETAILS.md:325-328` should say clearly that removing needs a view of one name.
