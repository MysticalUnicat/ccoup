# Ccoup ("C soup")

Piece 1: a FUSE view of a naked Ccoup project.

    make                      # needs libfuse3-dev
    ./ccoup new <project-dir> <mountpoint>       # make an empty project and mount it
    ./ccoup <project-dir> <mountpoint> [-D...]   # mount a project
    fusermount3 -u <mountpoint>
    make test

    ./ccoup decls <project-dir> <file> [-D...]   # list the declarations in a file
    ./ccoup deps <project-dir> <file> [-D...]    # list what a file uses
    ./ccoup includes <project-dir> <file> [-D...]  # work out a file's #include lines

    ./ccoup promote <project-dir> [-D...]                # list what could be managed
    ./ccoup promote <project-dir> <type> <name> [-D...]  # make it managed

`new` makes a project with a `main` that does nothing, a `Makefile` and the
directories below. The name of the project is that of its directory, which must be
new or empty. The mountpoint is made too if it does not exist.

`decls` parses the file, given relative to the project, with MIR's C front end
(in `src/unmanaged/mir`) and prints one line per declaration in it:

    $ ./ccoup decls example/demo src/managed/function_vec_push.c
    function vec_push 5-11 definition

`deps` also checks types, and lists every name the file uses that is declared
elsewhere, with the file that declares it:

    $ ./ccoup deps example/demo src/managed/function_vec_push.c
    function vec_grow src/managed/function_vec_grow.h
    global vec_pushes include/demo/global_vec_pushes.h
    struct vec include/demo/struct_vec.h

Names declared nowhere are listed first, as `unknown <name>`. System headers are
shown as `<path>`. That is where the name really is declared, which is not always
the header to include: `ENOMEM` is in `<asm-generic/errno-base.h>`.

`includes` works out the `#include` lines a file needs from the names in it, so
the file does not have to have any:

    $ ./ccoup includes example/demo src/managed/function_vec_grow.h
    #include <stdlib.h>
    #include "demo/struct_vec.h"

A name that the file does not declare itself is looked for in this order:

1. managed declarations, by file name: a call of `foo` means `function_foo.h`, or
   else `global_foo.h`; `foo` alone is the other way around; a type is
   `typedef_foo.h`, `struct_foo.h` and so on; constants are looked for in all
   managed enums
2. system names: C11, POSIX and common Linux ones, about 1600, are built in (see
   `src/managed/global_ccoup_system_headers.c`)
3. headers in `src/unmanaged/`

Other headers, such as a library's `<fuse3/fuse.h>`, must be included by hand and
are kept. If there are none, names found nowhere are reported.

All of these take `-D<name>[=<value>]` options for macros the project is compiled with.

## Project layout

    include/<project_name>/*.h   one header per declaration
    src/managed/*                one declaration per file:
                                 non-static function or global = .c,
                                 static function = .h
    src/unmanaged/*              anything
    Makefile                     compiles src/managed/*.c and src/unmanaged/*.c

Declaration file names are `<namespace>_<name>.<ext>`, namespace one of
`struct`, `enum`, `typedef`, `global`, `function`. Files start with
`// ccoup` comments for directives (none are defined yet).

## Mount

Everything in the project is passed through read/write. Added on top:

    /query/prefix/<prefix>.c     declarations whose name starts with <prefix>
    /query/with_dep/<name>.c     declarations with that name, and what they use
    /query/depends_on/<name>.c   declarations with that name, and what uses them
    /query/related_to/<name>.c   all of those
    /src/managed.c               all managed declarations
    /query/failed/<id>/          what could not be saved, and why

These are views: declarations from many files, each preceded by
`// ccoup <type> <name>`, for example `// ccoup function vec_push`. Saving one
changes the declarations, see below. A view exists for every name, so the ones in
`/query` are not listed. They are made anew whenever they are opened.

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
parsed with MIR. One that cannot be fully parsed but contains the prefix or name
somewhere is mentioned as `// ccoup unparsed <file>`, since declarations may be missing.

Functions and globals appear once, as their definition in `src/managed/`; their
forward declarations in `include/` are never shown. `#include` lines, `#pragma once`
and empty `// ccoup` lines are left out of the query output; the files themselves
keep them.

See `example/demo` for a small sample project.

## Promoting unmanaged code

`ccoup promote <project-dir>` lists the declarations in `src/unmanaged/` that can be
moved to managed files as they are. With a type and a name, it moves one:

    $ ./ccoup promote example/demo
    function say_hello src/unmanaged/hello.c:3
    1 of 1 unmanaged declarations can be promoted
    $ ./ccoup promote example/demo function say_hello
    changed include/demo/function_say_hello.h
    new src/managed/function_say_hello.c
    changed src/managed/function_main.c
    changed src/unmanaged/hello.c

- The declaration is taken out of its file, together with the comment right above
  it. (One on the first line of a file is taken to be about the file.)
- Its prototypes in unmanaged files go too, and their comments move to the new
  header. If there is a header for it in `include/` already, that one is used.
- Unmanaged code that uses it gets an `#include` of the new header, so it has to be
  compiled with `-Iinclude -Isrc/managed`, like managed code.
- `#include` lines of managed files are worked out again.

Some things cannot be moved, or not yet. Asking for one by name tells why:

- unions, static globals, and what shares its lines with something else, like
  `int a, b;` or `typedef struct foo { ... } foo;`
- what is between `#if` and `#endif`, is made by a macro, or uses a macro of the project
- what uses something that only its own file has: promote that first
- names that are defined more than once, or that a file with errors mentions

A promotion is first tried in a temporary copy. If any code would have new errors, or
use something that is no longer declared, nothing is changed. The list is made without
trying, so now and then something on it is refused.

## Saving a view

Open a view in an editor, change it and save it. Only declarations that were
changed are written, and their `#include` lines are worked out again.

- The code decides, not the marker. If `// ccoup function foo` is followed by a
  function `bar`, the files are renamed. Code that uses `foo` is not changed, other
  than its `#include` lines.
- The header of a non-static function or global follows its definition. Making it
  static, or no longer static, moves the code and removes or adds the header.
- To add a declaration, write it below a marker of its own, anywhere in the view:

      // ccoup function vec_pop
      int vec_pop(struct vec *v)
      {
          return v->data[--v->len];
      }

- Removing a declaration from the view does nothing. Delete its files to delete it.
- Unmanaged code replaces the lines it was read from.
- Code with errors is saved too, and keeps the `#include` lines it had. The errors
  are in the view the next time it is read, as `// ccoup error` lines, which are
  never saved.

A save is refused as a whole, and changes nothing, if it makes no sense: two
definitions below one marker, for example, or a name that is already taken.

### More than one view

The first line of a view has an id, which is different every time it is read:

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

### Editors

Views are saved when the file is closed. Editors that write to the file itself work;
those that write another one and rename it do not, since there can be no other
files next to a view. Vim and nano work as they are.

For Kakoune, add `source <ccoup>/tools/ccoup.kak` to your `kakrc`. It shows why a save
was refused, which Kakoune does not always notice by itself, and adds
`:ccoup-merge` to merge the buffer with the current code.

## Ccoup is a Ccoup project

Its own code is in `include/ccoup` and `src/managed`, with MIR as unmanaged code,
so it can be viewed through itself:

    mkdir -p /tmp/soup && ./ccoup . /tmp/soup
    cat /tmp/soup/query/prefix/ccoup_buf.c

All of its names start with `ccoup_` (`CCOUP_` for constants), except for `main`.

Unlike in the demo, the `Makefile` does not compile every unmanaged `.c`: most of
MIR's are fragments that `mir.c` and `c2mir.c` include.
