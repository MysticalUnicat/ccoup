Verdict: incomplete
Commit: 49ab8410231ec9cfe8eb49b8e0e873beed9e0844

Criteria: (Test names are from /home/unicat/ccoup/.claude/worktrees/command-save/tests/save.sh unless another file is named. The worktree is clean and HEAD is as given. In a fresh clone `make test` passed at the first try, with status 0 and no warnings; the `fusermount3` failure in options.sh did not occur. `save.sh` also passed with an address/undefined-behaviour sanitizer build, with no reports; leak checking was off.)

Tests since 71e1e9d: only `tests/save.sh` changed, in 4f8024b. It adds cases. The one changed line is `find -xdev` in `same()`, so that it does not walk into a mount. Nothing is weaker.

Assertions that 71e1e9d removed (compared with 400b7af), each contradicting the proposal as it is now:
- `run.sh`, declarations of `bad.c` shown: contradicts 14.
- `save.sh`, unmanaged syntax errors saved with an `error` line, also next to an old one and over several saves in a mount: contradicts 15.
- `save.sh`, code shown from a file with a syntax error, and correct code saved next to an old one: contradicts 14.
- "right and wrong" is kept, with an undeclared name instead of a syntax error.

1. Met. "Ids of views" (`again`: cache, `touch`, without the cache); `cache.sh`, first lines.
2. Met. "same id after a change", "same id for another query", "same id with other -D options", "a header added a declaration".
3. Met. The 13 `scenario` calls compare whole `src` and `include` with a save by writing to a mount.
4. Met. `saved`/`report`; "unchanged view", "changed body", "new declaration", "removed declaration", "bring back".
5. Met. "code with an error", "managed code with an undeclared name", "right and wrong", the undeclared-name cases.
6. Met. "stale view", "files put back", "stale again", "view printed by a refused save".
7. Met. "second save", "second rename", "view from a mount that is gone".
8. Met. "two definitions", "text that is not a view", "empty input", the loop of bad queries, "a file that is missing".
9. NOT met with the mount in problem 1: correct unmanaged code can't be saved there. Otherwise met: the loop over `none` and `mount`.
10. Met. "view from before mounting" (both edits), "forgotten view", "forgotten view with another name".
11. Met. "options from the cache"; `options.sh`.
12. Met. `query.sh`, `cache.sh`, `paths.sh`; "the report can be written" and the two checks after it.
13. Met. "saves at once", 5 rounds of 8.
14. Met. "error before/after/header the code", also from the cache and after a repair; `run.sh`, `bad.c`.
15. NOT met with the mount in problem 1: the repaired or correct view is refused as well. Otherwise met: "syntax error", "syntax error further down", "missing brace", "syntax error written", "syntax error repaired", "code that a managed change breaks through ...".
16. NOT met for an absolute `#include` (problem 3). Otherwise met: "typedef removed", "typedef renamed", "managed typedef and code that needs it", "code that needs a managed change through ...".
17. Met. "rename with a header included by hand", "renamed again", "managed typedef renamed that ... includes"; `remove.sh`.
18. Met for a syntax error. `promote.sh`, "a broken file"; I also ran the binaries of main and HEAD on such a project, and the output was the same. But see problem 2 for other files.
19. Met. "files made during saves", 40 rounds.
20. Met. The loop over `../../x.h`, `../../extra/z.h`, `../../../y.h`.

The problem of the last verification is fixed. I tried its three cases (correct code, broken code, rename through `extra/z.h`) in these setups, and all were right:
- without a mount
- mounted elsewhere, over the project itself, and inside it
- with `extra` as a symbolic link that leads out of the project
- with `../../extra/../include/...`

Problems:
1. **If the project is mounted over a directory above it, every save of unmanaged code is refused. It works on main.**
   - To see it: copy `example/demo` to `W/par/demo`, run `ccoup W/par/demo W/par`, read `W/par/query/prefix/say_hello.c`, change `{` to `{ ;` and write it back.
   - main (bf550a5): saved. HEAD: closing the file fails with ENOENT, and the reason is `cannot make a temporary copy to check unmanaged code in: No such file or directory`. Mounting over the grandparent gives the same. The previous commit of this branch that I tried, cdccaf8, fails too.
   - Cause: `ccoup_start_check` calls `ccoup_reach(c, c->root)`, which needs a link for each directory on the way to the project. `ccoup_link_dir` (/home/unicat/ccoup/.claude/worktrees/command-save/src/ccoup/function_ccoup_link_dir.h) lists those directories by their path, which is hidden by the mount then, so the next one is missing. The comment in `function_ccoup_original_path.h` says that a project below its own mount is meant to work.
   - In a scratch copy I let `ccoup_link_dir` always add `next`, also if the directory can be listed. That fixed the parent, but not the grandparent: there, the directory in between can't be opened at all. So directories above the project have to be made also if their originals are not found (ENOENT).
   - Add a test for both.

2. **The change in `src/unmanaged/mir/c2mir/c2mir.c` (`get_include_fname`) changes other commands, which the proposal doesn't ask for. It says "`promote` doesn't change".**
   - Headers are no longer found from the current directory, in any command.
   - Seen from the root of a copy of `example/demo`, with a file `src/unmanaged/cw.c` that has `#include "include/demo/struct_vec.h"` and a function `cw_f`:
     - `promote .`: main counts "1 of 2 unmanaged declarations", HEAD "1 of 1".
     - `promote . function cw_f`: the reason was "it uses vec, and Ccoup does not know what to include for that", and is now "src/unmanaged/ does not define it".
     - `decls` and `deps`: main lists the function and `struct vec`, HEAD prints only "error in opening file".
   - Either limit this to the check of a save, for example with an option of the parser, or have the user accept it and put it in the proposal. `DETAILS.md` mentions it only for views.

3. **Smaller: a managed header that is included by its absolute path is checked as it was before the save.**
   - With `#include "/<project>/include/demo/typedef_num_t.h"` in `num.c`, I changed `typedef int num_t;` to `typedef cnt_t num_t;` in the view `prefix num_`, together with code that needs it. The save is refused with a syntax error, against 16 as it is written.
   - `ccoup_reach_header` only handles paths in the copy, and the parser opens absolute ones directly.
   - Such an `#include` is unusual. If it is not worth fixing, the proposal and `DETAILS.md` should name it as an exception.

I found nothing else that has to be fixed.
