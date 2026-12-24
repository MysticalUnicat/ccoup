# Ccoup ("C soup")

A FUSE filesystem for C projects that keep one declaration per file. You read and
edit the code through views that collect the declarations you ask for, and Ccoup
keeps the files, headers and `#include` lines in order.

    make                                      # needs libfuse3-dev, libsqlite3-dev
    ./ccoup new <project> <mountpoint>        # make a project and mount it
    ./ccoup <project> <mountpoint> [-D...]    # mount a project
    fusermount3 -u <mountpoint>
    make test

There is a small project in `example/demo`, and Ccoup is one itself:

    mkdir -p /tmp/soup && ./ccoup . /tmp/soup
    cat /tmp/soup/query/depends_on/ccoup_buf_add.c

[DETAILS.md](DETAILS.md) has all the rules, with examples.

## Layout

    include/<module>/*.h   a header per declaration
    src/<module>/*         a function or global per file; static functions are .h
    src/unmanaged/*        ordinary C, any way you like

Files are called `<type>_<name>`, like `function_vec_push.c`; the types are `struct`,
`enum`, `typedef`, `global` and `function`. Modules divide a project into libraries and
programs: make a directory in `src/` to add one. Static functions are private to
their module. Compile with `-Iinclude -Isrc`.

## Views

The mount shows the project itself, plus:

    /query/prefix/<prefix>.c     names that start with <prefix>
    /query/with_dep/<name>.c     <name> and what it uses
    /query/depends_on/<name>.c   <name> and what uses it
    /query/related_to/<name>.c   all of those
    /query/module/<module>.c     a whole module, also /src/<module>.c
    /query/src.c                 all modules, also /src.c
    /query/errors/<file>         the errors in a file of the project, like src/unmanaged/hello.c
    /query/saved/<id>/report     what the last save of a view changed, and errors
    /query/check/<id>.c          write a view here to find out what saving it would do,
    /query/checked/<id>/report   which is then here

Each declaration follows a line that says what it is:

    // ccoup demo function vec_push
    // ccoup unmanaged function hello.c:3-hello.c:3

Settings choose how much of each declaration a view shows: `full`, the default, `signature`
(its comment and prototype, `extern` declaration or `struct <name>;`) or `marker` (only that
line). `targets` are what a view is about, and everything in `prefix`, `module` and `src`;
`users` use a target, `uses` are used by one, and `detail` is both. They are directories
below `/query`, in any order:

    cat /query/users=signature/depends_on/vec_push.c
    cat /query/targets=signature/uses=marker/with_dep/vec_push.c

Edit a view and save it to change the code:

- **Add** a declaration by writing it below a new `// ccoup <module> <type> <name>` line.
- **Rename** one by changing its name in the code. To rename its uses too, replace the
  name everywhere in its `depends_on` view, with `users=full`. Macros and hand-written
  prototypes in unmanaged code are not shown there, so check those yourself. If one of them
  needs an unmanaged typedef, renaming that is refused: change the file itself.
- **Move** one by changing the module in its line.
- **Remove** one by deleting it from its own `depends_on` view. Anything else that is
  missing from a view is left alone.
- Only what is shown in `full` can be changed. The rest has its level after its line, and can
  stay as it is or be left out, which never changes, moves or removes it.

Managed code with errors is saved, and the errors are shown in the view. (Without a mount,
only `ccoup save` tells them.) Unmanaged files with a syntax error are neither shown nor saved;
a view has a line `// ccoup unparsed <file>` for those that contain its name. Names that nothing
declares are no reason to refuse unmanaged code, but views do not tell them: `ccoup save` does.

`/query/errors/<file>` has the errors in a `.c` or `.h` file as it is now, managed or not, as
`<path>:<line>:<column>: <message>`, or the names that nothing declares. `<file>` is its path in
the project, so put `src/unmanaged/` before the one in a `// ccoup unparsed` line:

    cat /query/errors/src/unmanaged/hello.c

It is empty if there are none. Errors that are only about types are left out.

A save that makes no sense, or whose files have changed since the view was read, is refused
as a whole. `/query/failed/<id>/` then has the `reason`, and `base.c`, `yours.c` and
`current.c` for a three-way merge.

Editors have to write to the file itself, as Vim and nano do. For Kakoune, source
`tools/ccoup.kak`: it shows refused saves and adds `:ccoup-merge`.

## Other commands

    ./ccoup query <project> depends_on <name>           # print a view
    ./ccoup query <project> src                         # or prefix, with_dep, module …
    ./ccoup query <project> src --targets=signature     # with settings
    ./ccoup save <project> [<file>]                     # save one, or from standard input
    ./ccoup save --check <project> [<file>]             # only print what that would do
    ./ccoup promote <project>                           # unmanaged code that can be managed
    ./ccoup promote <project> <type> <name> [<module>]  # move it to a module
    ./ccoup decls <project> <file>                      # what a file declares
    ./ccoup deps <project> <file>                       # what it uses
    ./ccoup includes <project> <file>                   # the #include lines it needs

`query` and `save` use the mounted project if there is one, but do not need it:

    ./ccoup query example/demo depends_on vec_push > view.c
    ./ccoup save example/demo view.c

`save` prints the files that changed and the errors in the code, or why it was refused. The
errors include new ones in other managed files whose `#include` lines it changed, like callers
of a function that was renamed only in its own block. If the files have changed since the view
was printed, it prints the view as it is now. Without a mount, the view has to be printed again
after every save that changes it. One printed before mounting cannot be saved in the mount.

`save --check` changes nothing, and prints the same lines that the save would, or why it would
be refused, after `refused `. It exits with 0, or 1 if the save would be refused. The view can
be checked again and then saved. A report without errors does not mean that nothing breaks:
see [DETAILS.md](DETAILS.md) for what a save does not look at.

Without a mount, they use `.ccoup-cache.db`, where Ccoup keeps what it found in files. That can
be deleted at any time, and should not be committed.

All take `-D<name>[=<value>]` for the macros a project is compiled with, anywhere after
the name of the command. Without one that it needs, an unmanaged file can have a syntax
error, and is left out then. Headers of other libraries have to be included by hand, and are
kept.

## License

Public domain, see `LICENSE`. C is parsed with [MIR](https://github.com/vnmakarov/mir),
in `src/unmanaged/mir`, which has the MIT license.
