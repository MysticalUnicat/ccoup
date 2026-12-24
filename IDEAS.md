# Ideas from using Ccoup

What was a pain and what helped, written down after real work with Ccoup, for choosing what to
improve next. Newest first. An entry stays as it was written; what became of its ideas is in the
table.

| Idea | From | State |
|---|---|---|
| Promote everything at once | kilo 1 | done in the branch `promote-all`, not merged yet |
| Tell what blocks the rest | kilo 2 | done in the branch `promote-all`, not merged yet |
| Handle common C: `typedef struct`, static globals, constant macros | kilo 3 | open |
| Write the size of arrays in the header | kilo 4 | open; `--all` now tells it as a cause |
| `__attribute__`, the reason for `#define`, what is left of a file | kilo 5 | open |
| Import a C file into a new project | kilo 6 | open; `--all` is the larger half of it |
| Unmounting in the tests fails when the computer is busy | kilo 7, promote-all 6 | open |
| Views of several exact names | promote-all 1 | open |
| Tell which users a changed signature leaves behind | promote-all 2 | open |
| Search the text of declarations | promote-all 3 | open |
| Remember the `-D` options of a project | promote-all 4 | open |
| Faster list of what can be promoted | promote-all 5 | open |

## 2026-12-24: adding `promote --all` to Ccoup, with Ccoup

All C changes to Ccoup itself were made with `ccoup query`, `save --check` and `save`, without a
mount. This time it was about editing code, where the entry below is about bringing code in.

### Pain points, most worthwhile first

1. **There is no view of just the declarations I name.** `prefix` also takes longer names, and the
   others add users or uses. To read up on the code I ran 18 queries in a row, and to change six
   functions in one save I cut them out of the view of everything with `awk`. Something like
   `ccoup query . names ccoup_can_promote ccoup_find_cause` would do for both.
2. **A changed signature is saved without a word about its callers.** I gave two functions another
   parameter, and `save` did not mention the callers that were still to be changed; the compiler
   does that later. In `example/demo`, another parameter for `vec_push` gives no `error` line, and
   then the build fails. DETAILS.md says that this is not looked for. Ccoup knows the users, so it
   could at least name those that were not changed in the same save.
3. **Text cannot be searched through Ccoup.** To find where a message like "there is no module" is
   made, I used `grep` on the files and then a query for the function. A view of the declarations
   that contain a text, such as `query . text "no module"`, would save that step.
4. **The `-D` options have to be repeated.** Saving `main` without them gave an error from
   `fuse_common.h` that had nothing to do with the change. Giving them only for the save does not
   help: it is refused, as the view was printed with others. A project could remember its options.
5. **The list of `promote` is slow in a large project, and the new summary made it slower.** For
   Ccoup itself, with 2585 unmanaged declarations, it went from 4.5 to about 12 seconds, the latter
   while tests were running. Files with errors are read again for every declaration, so reading them
   once is the first thing to try.
6. **The tests fail now and then when several run at once.** `save` and `levels_save` stopped with
   "Device or resource busy" when unmounting, and passed when they were run again. This is the same
   as item 7 below, and happened in two of the three full runs over both tasks.

### Most useful

- **One save for many declarations.** The first one changed two functions and added ten
  declarations. Files, headers and `#include` lines were all right, and once the callers were
  changed too, it built without warnings.
- **`depends_on`, with `users=signature` where the bodies do not matter.** It gave a function and
  what calls it in one text, which is what one needs before changing it.
- **`save --check`.** It showed the files that a save would make before there were any. It was the
  feature I could not judge last time.
- **No mount needed.** Query, edit with a script, check and save worked in a worktree like any other
  command.
- **Views are plain text.** They can go through `clang-format`, with the project's style, and be
  saved.

Renaming was not needed, so this says nothing about it.

## 2026-12-24: porting kilo to Ccoup

The pain points were almost all in `promote`, and so was the most useful feature. This comes from one
port, so it says little about day-to-day editing.

### Pain points, most worthwhile first

1. **`promote` moves one declaration at a time.** I had to write a loop that listed, promoted and
   listed again for about a dozen rounds, because each move unlocked others.
   `promote --all [<module>]` could follow the dependency order itself.
2. **The list doesn't say what is blocking the rest.** I got "6 of 49 can be promoted" and had to ask
   about the others by name. Showing the root causes would help most, for example "`E` is static,
   blocks 30 others".
3. **The most common C idioms need hand edits.** For kilo these were:
   - **`typedef struct foo {...} foo;`**: `promote` could split it into two declarations.
   - **`static` globals**: it could offer to make them shared when the name is free.
   - **Constant `#define`s**: it could suggest an enum. This is harder to do safely, so I'd start with
     a suggestion only.
4. **Arrays without a written size break `sizeof` in other files.** `HLDB[]` was listed as promotable
   but then refused. Ccoup could count the elements and write `extern ... HLDB[1]` in the header.
5. **Smaller things in `promote`:**
   - `__attribute__` is treated as an unknown name, which blocked `handleSigWinCh` and, through it,
     `initEditor` and `main`.
   - A `#define` inside a function is reported as "an #if or the like", which sent me looking for the
     wrong thing.
   - The emptied `kilo.c` kept about 45 `#include` lines and its section headings, so I had to check
     it and delete it myself.
6. **There is no import path.** `ccoup new` also mounts the project, so I built the directories by
   hand and copied the demo's Makefile. Something like `ccoup import <file.c> <project>` could do that
   plus item 1.
7. **`levels_save` looks flaky.** It failed once with "device busy" on unmount while other suites ran.
   Retrying the unmount for a moment would probably fix it.

### Most useful

- **The trial run before each promotion.** It caught the `HLDB` problem before any file changed, and
  no step left a broken build.
- **Worked-out `#include` lines and headers.** I wrote none by hand for 54 declarations, and the
  result built without warnings under `-Wall -Wextra`. This is what made the port practical.
- **Specific refusals.** "It uses `struct abuf`, promote that first" told me exactly what to do.
- **Renaming through `depends_on`.** One `sed` over one view renamed `abAppend` everywhere, and the
  report listed each changed file.
- **`query src`.** Having the whole program as one text let me diff the port against the original.

I didn't use `save --check`, and used the detail levels only in a README example, so I can't judge
those.

I'd start with items 1 and 2 together: they share the same dependency information and would have saved
the most work here.
