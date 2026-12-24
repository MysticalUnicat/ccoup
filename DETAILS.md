# Ccoup in detail

The long version of [README.md](README.md).

    make                      # needs libfuse3-dev, libsqlite3-dev
    ./ccoup new <project-dir> <mountpoint>       # make an empty project and mount it
    ./ccoup <project-dir> <mountpoint> [-D...]   # mount a project
    fusermount3 -u <mountpoint>
    make test

    ./ccoup decls <project-dir> <file> [-D...]   # list the declarations in a file
    ./ccoup deps <project-dir> <file> [-D...]    # list what a file uses
    ./ccoup includes <project-dir> <file> [-D...]  # work out a file's #include lines

    ./ccoup query <project-dir> <query> [<name>] [-D...]  # print a view
    ./ccoup save <project-dir> [<file>] [-D...]          # save one
    ./ccoup save --check <project-dir> [<file>] [-D...]  # find out what that would do

    ./ccoup promote <project-dir> [-D...]                # list what could be managed
    ./ccoup promote <project-dir> <type> <name> [<module>] [-D...]  # make it managed

`new` makes a project with a `main` that does nothing, a `Makefile` and the
directories below. Its first module is called like the directory of the project, which
must be new or empty. The mountpoint is made too if it does not exist.

`decls` parses the file, given relative to the project, with MIR's C front end
(in `src/unmanaged/mir`) and prints one line per declaration in it:

    $ ./ccoup decls example/demo src/demo/function_vec_push.c
    function vec_push 5-11 definition

`deps` also checks types, and lists every name the file uses that is declared
elsewhere, with the file that declares it:

    $ ./ccoup deps example/demo src/demo/function_vec_push.c
    function vec_grow src/demo/function_vec_grow.h
    global vec_pushes include/demo/global_vec_pushes.h
    struct vec include/demo/struct_vec.h

Names declared nowhere are listed first, as `unknown <name>`. System headers are
shown as `<path>`. That is where the name really is declared, which is not always
the header to include: `ENOMEM` is in `<asm-generic/errno-base.h>`.

`includes` works out the `#include` lines a file needs from the names in it, so
the file does not have to have any:

    $ ./ccoup includes example/demo src/demo/function_vec_grow.h
    #include <stdlib.h>
    #include "demo/struct_vec.h"

A name that the file does not declare itself is looked for in this order:

1. managed declarations, those of the file's own module first, by file name: a call of
   `foo` means `function_foo.h`, or else `global_foo.h`; `foo` alone is the other way
   around; a type is `typedef_foo.h`, `struct_foo.h` and so on; constants are looked for in all
   managed enums
2. system names: C11, POSIX and common Linux ones, about 1600, are built in (see
   `src/ccoup/global_ccoup_system_headers.c`)
3. headers in `src/unmanaged/`

Other headers, such as a library's `<fuse3/fuse.h>`, must be included by hand and
are kept. If there are none, names found nowhere are reported.

All of these take `-D<name>[=<value>]` options for macros the project is compiled with.
For `decls`, `deps`, `includes`, `promote`, `query` and `save`, they can be anywhere after the
name of the command, and any other option is an error. Every word that starts with `-` is taken
as an option, so a project or file with such a name is given as `./<name>`. When mounting,
options follow the mountpoint, and others than `-D` are passed to FUSE.

## Project layout

    include/<module>/*.h   one header per declaration
    src/<module>/*         one declaration per file:
                           non-static function or global = .c,
                           static function = .h
    src/unmanaged/*        anything
    Makefile               compiles all of it

A project has one or more modules: the directories in `src/`, other than `unmanaged`.
They are there for humans, to divide the soup into libraries and programs:

    src/lib_1  src/lib_2  src/tool  src/unmanaged

To add one, make the directory `src/<module>`. Any module can use the others; only
static functions are private to theirs, so two modules can have different ones with the
same name. Other names should be in one module only, apart from `main`: if not, each
module sees its own, and the others see the first in alphabetical order.

The `Makefile` that `new` writes makes a program out of every module with a `main`. All
modules without one, and `src/unmanaged/*.c`, are compiled into each program. Code is
compiled with `-Iinclude -Isrc`.

Declaration file names are `<namespace>_<name>.<ext>`, namespace one of
`struct`, `enum`, `typedef`, `global`, `function`. Files start with
`// ccoup` comments for directives (none are defined yet).

## Mount

Everything in the project is passed through read/write. Added on top:

    /query/prefix/<prefix>.c     declarations whose name starts with <prefix>
    /query/with_dep/<name>.c     declarations with that name, and what they use
    /query/depends_on/<name>.c   declarations with that name, and what uses them
    /query/related_to/<name>.c   all of those
    /query/module/<module>.c     all declarations in a module
    /query/src.c                 all managed declarations
    /src/<module>.c              the same as /query/module/<module>.c
    /src.c                       the same as /query/src.c
    /query/errors/<file>         the errors in a file of the project (see "Errors in a file")
    /query/failed/<id>/          what could not be saved, and why
    /query/saved/<id>/report     what the last save of a view changed, and errors
    /query/check/<id>.c          write a view here to find out what saving it would do,
    /query/checked/<id>/report   which is then here (see "Finding out what a save would do")

All but the last five are views: declarations from many files, each preceded by
`// ccoup <module> <type> <name>`, for example `// ccoup demo function vec_push`.
Saving one changes the declarations, see below. Views are made anew whenever they are
opened.

Those of modules, and `src.c`, are listed. The others in `/query` are not, since there is
one for every name. Finding the size of a view makes the whole view, so `ls -l /query` and
tools that walk the mount, like `grep -r`, can take a while.

A prefix matches in every namespace, ignoring case: `prefix/vec_.c` has `vec_push` but
not `struct vec`; `prefix/vec.c` has both. The other queries want a whole name, in any
namespace: `depends_on/vec.c` is about `struct vec`, and about a function `vec` if there
is one. The name of a constant stands for its enum, and using a constant counts as using
the enum.

What something uses is only followed one step, and macros are not followed. If a
managed file has a syntax error, its `#include` lines tell what it uses. The first
query about a name used in large unmanaged files can take a few seconds.

Definitions found in `src/unmanaged/` follow, as they are in the file, with their
place (relative to `src/unmanaged/`) instead of a name:

    // ccoup unmanaged function hello.c:3-hello.c:3

Managed files are trusted to hold what their name says; unmanaged ones are
parsed with MIR. If there is a syntax error in one or in a header that it includes, or a header
is not found, nothing in the file is shown. It is mentioned as `// ccoup unparsed <file>` if it
contains the prefix or name somewhere. (So if `foo` uses something in such a file, but the file
does not contain `foo`, `with_dep/foo.c` lacks it without saying so.) This also goes for:

- valid C that MIR does not know
- files that are only valid where they are included, like a header that needs a typedef from
  elsewhere
- files that need a `-D` option that was not given

Change such files themselves. `/query/errors/src/unmanaged/<file>` tells what is wrong with one,
see below. Without a mount, `ccoup decls <project-dir> src/unmanaged/<file>` does, with the same
`-D` options.

Functions and globals appear once, as their definition in `src/<module>/`; their
forward declarations in `include/` are never shown. `#include` lines, `#pragma once`
and empty `// ccoup` lines are left out of the query output; the files themselves
keep them.

See `example/demo` for a small sample project.

### Errors in a file

`/query/errors/<file>` has the errors in a file of the project. `<file>` is its path in the
project, for managed and unmanaged files alike. A `// ccoup unparsed` line gives the path in
`src/unmanaged/`, so that has to be put before it:

    $ cat /query/errors/src/unmanaged/syn.c
    src/unmanaged/syn.c:1:24: syntax error on } (expected '}'):
    src/unmanaged/syn.c:1:24: syntax error on } (expected '<statement>'):
    src/unmanaged/syn.c:2:1: syntax error on int (expected '<statement>'):
    src/unmanaged/syn.c:1:13: unfinished compound statement

- These are MIR's messages, as `<path>:<line>:<column>: <message>`. The path is where the error
  is, which can be a header: relative to the project, or `<header.h>` for a system header. A
  message without a place has only the path of the file asked for.
- If there are none, it has the names that nothing declares, as
  `<path>:<line>: nothing declares <name>`. Only names in the file itself are looked at: ask for
  the errors of a header that it includes to see those in there.
- If there are none of those either, it is empty. Errors that are only about types are left out;
  `ccoup deps` prints them.

The file is parsed as it is on disk, with its own `#include` lines and the `-D` options of the
mount. So a managed file that lacks an `#include` after it was changed by hand has errors here,
although saving it in a view would add the line. The errors are worked out whenever the file is
read, so they are never out of date. For a large file that can take a few seconds, and other
queries wait meanwhile.

There is one for each `.c` and `.h` file right in `src/<module>/` or `include/<module>/`,
whatever its name, and anywhere in `src/unmanaged/`, but not for links and names that start with
a dot. They are read-only. If the file itself cannot be read, its errors cannot either. The
directories that lead to such files are there too, but are listed as empty: finding the sizes of
the errors files would parse the whole project whenever something walks the mount.

## How much a view shows

Most questions about code are answered by which declarations are involved and how they are
called, not by their bodies. Settings choose how much of each declaration a view shows. In
the mount they are directories in `/query`, before the query and in any order; `ccoup query`
takes them as options:

    cat /query/users=signature/depends_on/vec_push.c
    cat /query/targets=signature/src.c
    cat /query/uses=marker/users=signature/related_to/vec_push.c
    ./ccoup query example/demo depends_on vec_push --users=signature

| Setting | For | Default |
|---|---|---|
| `targets` | what has the name asked for in `with_dep`, `depends_on` and `related_to`; everything in `prefix`, `module` and `src` | `full` |
| `users` | what uses a target | `full` |
| `uses` | what a target uses | `full` |
| `detail` | `users` and `uses`, unless they are given themselves | `full` |

Each takes one of these levels:

| Level | Shows |
|---|---|
| `full` | all of it, as without settings |
| `signature` | the comment above it, if `full` shows that, and its signature |
| `marker` | only its `// ccoup` line |

| Declaration | Signature |
|---|---|
| function | its prototype, ending in `;` |
| global | its `extern` declaration; for a static one, its declaration without the value |
| struct, union | `struct <name>;`, `union <name>;` |
| enum, typedef | all of it |

A declaration that is more than one of these, like a function that uses a target and is used
by one, has the most detailed level of them. Using itself does not count, nor does a use within
the same lines of unmanaged code, as in `typedef struct s { ... } t;`. Lines like that, which
declare more than one thing, are shown at their level with all of their text, and so is
managed code with an error before its body or value. An error in a body does not matter.
`// ccoup error` lines are only shown in full.

A declaration that is not shown in full has its level after its marker:

    // ccoup view 1a2b3c4d: depends_on vec_push; users=signature (4 declarations)

    // ccoup demo function main signature
    /* The program. */
    int main(void);

    // ccoup demo function vec_push
    void vec_push(struct vec *v, int x)
    ...

The first line has the settings that are not the default, as `targets`, `users` and `uses`,
in that order. A setting for something a query does not have, like `users` for `with_dep`,
changes nothing else. Settings directories have the query types, `module` and `src.c`, but
not `errors`, `failed`, `saved`, `check` and `checked`; they are not listed in `/query`. A setting
that does not exist, or one given twice, is no path in the mount, and makes `ccoup query` exit
with status 2.

## Promoting unmanaged code

`ccoup promote <project-dir>` lists the declarations in `src/unmanaged/` that can be
moved to managed files as they are. With a type and a name, it moves one, to the module
given after that. The module can be left out if there is only one.

    $ ./ccoup promote example/demo
    function say_hello src/unmanaged/hello.c:3
    1 of 1 unmanaged declarations can be promoted
    $ ./ccoup promote example/demo function say_hello
    new src/demo/function_say_hello.c
    changed src/demo/function_main.c
    changed src/unmanaged/hello.c

- The declaration is taken out of its file, together with the comment right above
  it. (One on the first line of a file is taken to be about the file.)
- Its prototypes in unmanaged files go too, and their comments move to the new
  header. If there is a header for it in `include/` already, that one is used.
- Unmanaged code that uses it gets an `#include` of the new header, so it has to be
  compiled with `-Iinclude -Isrc`, like managed code.
- `#include` lines of managed files are worked out again.

The output has the files that are different afterwards. `include/demo/function_say_hello.h`
was written by hand already, and stays as it is.

Some things cannot be moved, or not yet. Asking for one by name tells why:

- unions, static globals, and what shares its lines with something else, like
  `int a, b;` or `typedef struct foo { ... } foo;`
- what is between `#if` and `#endif`, is made by a macro, or uses a macro of the project
- what uses something that only its own file has: promote that first
- names that are defined more than once, or that a file with errors mentions

A promotion is first tried in a temporary copy. If any code would have new errors, or
use something that is no longer declared, nothing is changed. The list is made without
trying, so now and then something on it is refused.

## Queries without opening a file

`ccoup query` prints the same views:

    ./ccoup query example/demo depends_on vec_push
    ./ccoup query example/demo module demo
    ./ccoup query example/demo src

If the project is mounted, by any path, the view comes from there and can be saved there.
If not, its first line says so, and `ccoup save` can save it, see below.

Parsing takes time, so what was found in files is kept in an SQLite database,
`.ccoup-cache.db` in the project. It is made again whenever the project is mounted, and
then filled for all files in the background. While mounted, everything that is parsed is
written to it too, and no other process can use it; the mount does not show it.

When nothing is mounted, `query`, `save`, `promote` and `includes` use it, and add what is
missing. They only check that a file, and the headers it includes, have the same size and
times as when it was parsed. It is made again if it is damaged or from another build of
Ccoup, so it can be deleted at any time.

It is for one set of `-D` options. Without any, `query` and `save` use those that it was made
with; with others, they make it again. Which unmanaged files can be parsed, and so shown and
saved, can depend on them. `promote` and `includes` do without it if theirs differ.

## Saving a view

Open a view in an editor, change it and save it. Only declarations that were
changed are written, and their `#include` lines are worked out again.

- The code decides, not the marker. If `// ccoup demo function foo` is followed by a
  function `bar`, the files are renamed. Code that uses `foo` is not changed, other
  than its `#include` lines.
- Changing the module in a marker moves the declaration to that module.
- The header of a non-static function or global follows its definition. Making it
  static, or no longer static, moves the code and removes or adds the header.
- To add a declaration, write it below a marker of its own, anywhere in the view:

      // ccoup demo function vec_pop
      int vec_pop(struct vec *v)
      {
          return v->data[--v->len];
      }

  The module can be left out of the marker where it is clear: in the view of
  a module, or if there is only one module.
- Removing a declaration from the view does nothing. Delete its files to delete it.
- The exception is the declaration that a `depends_on` view is about: leaving that out
  removes it. So replacing a name everywhere in `depends_on/<name>.c`, markers included,
  renames it. If it is in a later save of the same view, it is put back as it was.
- Only what a view shows in full can be changed. The rest may stay as it is, or be left out,
  which never removes or moves it, also when it is the declaration that a `depends_on` view is
  about. A save is refused if such a declaration is different, has another level after its
  marker or none, or if a declaration in full or a new one has a level.
- So renaming everywhere also renames the uses only in a view with `users=full`. With
  `users=signature`, the bodies that use the name are not there, and are not changed; a save
  that changes the name in a signature is refused.
- Unmanaged code replaces the lines it was read from.
- Managed code with errors is saved too, and keeps the `#include` lines it had. The errors
  are in the view the next time it is read, as `// ccoup error` lines, which are
  never saved. Without a mount, only the output of `ccoup save` has them. After the file itself is
  changed, or the project is mounted again, only `/query/errors/<file>` has them.
- An unmanaged file is not saved with a syntax error, see below. Names that nothing declares
  are, and are told by `ccoup save`, in `/query/saved/<id>/report` and in `/query/errors/<file>`.

A save is refused as a whole, and changes nothing, if it makes no sense: two
definitions below one marker, for example, or a name that is already taken.

It is also refused if an unmanaged file that it changes would have a syntax error then, or a
header that the file includes. The file is checked with everything else that the save changes.
The reason tells where the error is: below which marker, or else in which file, with the line as
it would be in the new file:

    unmanaged function um.c:6-um.c:6: line 6: syntax error on ; (expected '<statement>'):
    src/unmanaged/um.c: line 7: syntax error on int (expected '<statement>'):

Unmanaged files that a save does not change are not checked. If it breaks one, for example by
changing a header, that is no longer shown, and `/query/errors/<file>` tells why.

A rename still misses what a view does not show: macros, and prototypes written by hand
in unmanaged files. If one of those uses an unmanaged typedef, renaming that everywhere would
leave a syntax error, so it is refused: change the file itself. An `#include` that was written
by hand in unmanaged code stays as it is, too. If its header is gone after the save, the file
is saved but cannot be checked, which is told as an error, and it is not shown until the
`#include` is changed in the file.

### More than one view

The first line of a view has an id, which is different every time it is read from a mount:

    // ccoup view 59e5d387: prefix vec_ (3 declarations)

Ccoup remembers the last 500 views and the files each was made from. When one of
those files has changed since, by saving another view or in any other way, the save
fails ("Stale file handle"). Nothing is lost: `/query/failed/<id>/` then has

    reason      why it was refused
    base.c      the view as it was read
    yours.c     what could not be saved
    current.c   the view as it is now, with a new id

which is what a three-way merge needs. The result has the new id, so it can be saved:

    cd <mountpoint>/query/failed/59e5d387
    git merge-file -p yours.c base.c current.c > /tmp/merged.c
    cat /tmp/merged.c > ../../prefix/vec_.c

Conflict markers have to be resolved first; a view with any left is refused.
Views are forgotten when the project is unmounted.

### From the command line

`ccoup save` reads a view from a file, or from standard input, and saves it by the same
rules. It prints each file that is different afterwards, and the errors in the code:

    $ ./ccoup query example/demo depends_on vec_push > view.c
    $ sed -i 's/vec_pushes++/vec_pushes += /' view.c
    $ ./ccoup save example/demo view.c
    changed src/demo/function_vec_push.c
    error demo function vec_push: line 6: syntax error on ; (expected '<statement>'):
    error demo function vec_push: line 2: unfinished compound statement

Those are errors in the declarations that the save changed. Line numbers are those in the file,
and types are not checked. In managed code, they are syntax errors and names that nothing
declares. In unmanaged code, where a syntax error makes the save refused, they are:

- names that nothing declares, also if that was so before. A name that Ccoup cannot know, such
  as a macro from the `Makefile` that is not given with `-D`, is told every time that code which
  uses it is changed.
- an `#include` that is not found, with the file that could not be checked because of it:

      error src/unmanaged/user.c: line 2: cannot find demo/function_vec_push.h, so src/unmanaged/user.c was not checked

Last come the errors of other managed files, whose `#include` lines the save changed without
changing their code, whether they are in the view or not. Only those that such a file did not
have before are told, like those of a caller after a rename in only the function's own block:

    $ ./ccoup query example/demo depends_on vec_push > view.c
    $ sed -i 's/^void vec_push(/void vec_add(/' view.c
    $ ./ccoup save example/demo view.c
    deleted include/demo/function_vec_push.h
    deleted src/demo/function_vec_push.c
    new src/demo/function_vec_add.c
    new include/demo/function_vec_add.h
    changed src/demo/function_main.c
    error src/demo/function_main.c: nothing declares vec_push

The status is 0 if the view was saved, also with errors in the code or if there was nothing
to change. It is 1 if the save was refused, and 2 if the command was called wrongly or the
file cannot be read. Why goes to standard error. If the files have changed since the view was
read, standard output gets the view as it is now, with a new id, which can be changed and
saved.

If the project is mounted, the view is saved there. The mount keeps what the last save of
each view did in `/query/saved/<id>/report`, also for views that were saved by writing to them.

Without a mount, nothing remembers a view. So its id is made from its query and settings, the
`-D` options, its files and its declarations, and the first line ends with a hash of the query
without the settings:

    // ccoup view 1a2b3c4d: depends_on vec_push (2 declarations), not mounted 9e01f7aa

To save it, Ccoup makes the view again, and refuses the save if the id is not the same. So:

- After a save that changes what the view shows, print it again for the next change. From a
  mount, the same view can be saved again and again.
- A new declaration that belongs in the view makes it old, too.
- It works again when the files are as they were.
- The errors are only told by the save, not by the next `ccoup query`.
- The view is made with the settings in its first line. Changing them makes it old; one that
  does not exist is refused, also when a rename replaced a level, like a function called
  `signature`.

If the query in the first line does not fit the hash, because a name was replaced everywhere,
Ccoup looks for the name that does. It does not find a prefix in other case than the names
it matches, nor a name that is gone, as when the same rename is saved twice. While mounted,
it does not find names in unmanaged code that need the `-D` options of the mount.

Several `ccoup save` and `ccoup save --check` at once wait for each other, but nothing keeps
out editors, `ccoup promote` or a mount that starts meanwhile.

A view that was printed without a mount cannot be saved in a mount, since everyone who
prints it gets the same id. `ccoup save` prints that of the mount instead.

### Finding out what a save would do

`ccoup save --check` plans the save as `ccoup save` would, prints what it would do, and stops.
`--check` can be anywhere after `save`; other commands refuse it. For the rename above, before
it is saved:

    $ ./ccoup save --check example/demo view.c
    deleted include/demo/function_vec_push.h
    deleted src/demo/function_vec_push.c
    new src/demo/function_vec_add.c
    new include/demo/function_vec_add.h
    changed src/demo/function_main.c
    error src/demo/function_main.c: nothing declares vec_push

The lines are those of the save, in the same order. If the save would be refused, there are
only its reasons, each after `refused `: a view whose files have changed, an id that is not
known, a block that is not shown in full and was changed, a setting in the first line that does
not exist, a syntax error that the save would leave in an unmanaged file, or text that is not a
view. Unlike those of a save, they go to standard output. A check does not print the view as it
is now when its files have changed; `ccoup query` does.

The status is 0 if the view would be saved, also with errors in the code, 1 if it would be
refused, and 2 if the command was called wrongly or the check could not be made, as when the
file cannot be read or the mount is gone.

A check changes no file, nor the view: the same text can be checked again, and then saved. It
adds nothing to `/query/failed`. Like a save, it makes the view again from its first line
without a mount, and takes the same lock, so that it does not see a save half done.

In a mount, write the view to `/query/check/<id>.c`, with the id of its first line. Closing the
file runs the check; the report is then in `/query/checked/<id>/report`, for as long as the
view is remembered. Closing succeeds also when the save would be refused, and fails with
"Invalid argument" if the first line has another id. `/query/check/<id>.c` is there for the
views that the mount remembers with their text, but is not listed, and reading it gives
nothing. Views with settings are checked there too, by their id. `ccoup save --check` does this
if the project is mounted. Checks by the command wait for each other until they have read the
report, but editors that write to `/query/check/<id>.c` do not, so two checks of the same view
at once can get each other's report.

A report without `error` lines does not mean that nothing breaks. A save does not look for:

- users of a declaration that keeps its name, such as a function with other parameters or a
  struct without a member
- names that are declared nowhere, in managed files that include a header Ccoup does not
  know, such as `<fuse3/fuse.h>`
- errors in unmanaged files that the save does not change, also when it changes a header they
  include

### Editors

Views are saved when the file is closed. Editors that write to the file itself work;
those that write another one and rename it do not, since there can be no other
files next to a view. Vim and nano work as they are.

For Kakoune, add `source <ccoup>/tools/ccoup.kak` to your `kakrc`. It shows why a save
was refused, which Kakoune does not always notice by itself, and adds
`:ccoup-merge` to merge the buffer with the current code. Writing to `/query/check/<id>.c`
is left alone, as it is not saved.

## Ccoup is a Ccoup project

Its own code is in the module `ccoup`, with MIR as unmanaged code,
so it can be viewed through itself:

    mkdir -p /tmp/soup && ./ccoup . /tmp/soup
    cat /tmp/soup/query/prefix/ccoup_buf.c

All of its names start with `ccoup_` (`CCOUP_` for constants), except for `main`.

Unlike that of a new project, the `Makefile` does not compile every unmanaged `.c`:
most of MIR's are fragments that `mir.c` and `c2mir.c` include.
