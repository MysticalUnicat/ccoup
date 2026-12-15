# Ccoup ("C soup")

Piece 1: a FUSE view of a naked Ccoup project.

    make                      # needs libfuse3-dev
    ./ccoup <project-dir> <mountpoint>
    fusermount3 -u <mountpoint>
    make test

    ./ccoup decls <project-dir> <file> [-D...]   # list the declarations in a file
    ./ccoup deps <project-dir> <file> [-D...]    # list what a file uses
    ./ccoup includes <project-dir> <file> [-D...]  # work out a file's #include lines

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
   `src/managed/global_system_headers.c`)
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
    Makefile                     compiles every .c under src/ into one executable

Declaration file names are `<namespace>_<name>.<ext>`, namespace one of
`struct`, `enum`, `typedef`, `global`, `function`. Files start with
`// ccoup` comments for directives (none are defined yet).

## Mount

Everything in the project is passed through read/write. Added on top:

    /query/prefix/<prefix>.c   read-only; every declaration in include/*/ and
                               src/managed/ whose name starts with <prefix>,
                               concatenated, each preceded by `// ccoup <type> <name>`,
                               for example `// ccoup function vec_push`

Definitions found in `src/unmanaged/` follow, as they are in the file, with their
place (relative to `src/unmanaged/`) instead of a name:

    // ccoup unmanaged function hello.c:3-hello.c:3

Managed files are trusted to hold what their name says; unmanaged ones are
parsed with MIR. One that cannot be fully parsed but contains the prefix somewhere
is mentioned as `// ccoup unparsed <file>`, since declarations may be missing.

Functions and globals appear once, as their definition in `src/managed/`; their
forward declarations in `include/` are never shown. `#include` lines, `#pragma once` and empty `// ccoup` lines are left out of the
query output; the files themselves keep them.

The prefix matches the C name in every namespace (not the file name), ignoring case: `vec_.c` gives `vec_push`
but not `struct vec`; `vec.c` gives both. The query is regenerated on every open.

See `example/demo` for a small sample project.

## Ccoup is a Ccoup project

Its own code is in `include/ccoup` and `src/managed`, with MIR as unmanaged code,
so it can be viewed through itself:

    mkdir -p /tmp/soup && ./ccoup . /tmp/soup
    cat /tmp/soup/query/prefix/buf.c

Unlike in the demo, the `Makefile` does not compile every `.c` under `src/`: most
of MIR's are fragments that `mir.c` and `c2mir.c` include.
