# See the errors in a file, in the mount

## Problem

When MIR finds an error in a file, the mount says little or nothing about it:

- An unmanaged file with a syntax error, or with a header that is not found, is left out of views.
  All that is told is `// ccoup unparsed <file>`, and only in views whose name the file contains.
- A managed file has `// ccoup error` lines only if this mount saved it with the error. After an
  edit of the file itself, or after mounting again, its view shows the broken code without a word.

`ccoup decls <project> <file>` prints what is wrong, but has to be given the `-D` options of the
mount again: without them it can find other errors than the mount did.

## Proposal

    /query/errors/<file>

has the errors in a file of the project. `<file>` is its path in the project, as in the reports
of saves, for managed and unmanaged files alike:

    $ cat /tmp/soup/query/errors/src/unmanaged/syn.c
    src/unmanaged/syn.c:1:24: syntax error on } (expected '}'):
    src/unmanaged/syn.c:1:24: syntax error on } (expected '<statement>'):
    src/unmanaged/syn.c:2:1: syntax error on int (expected '<statement>'):
    src/unmanaged/syn.c:1:13: unfinished compound statement

`// ccoup unparsed syn.c` gives the path relative to `src/unmanaged/`, so that has to be put
before it. That line stays as it is.

### What it has

- MIR's messages, in its order and words, as `<path>:<line>:<column>: <message>`. This is the
  form that compilers use and editors can jump to. The path is where the error is, which can be a
  header: relative to the project, or `<header.h>` for a system header. A message without a
  place gets the path of the file asked for.
- If MIR finds none, the names that nothing declares, as
  `<path>:<line>: nothing declares <name>`. MIR accepts calls of undeclared functions, so
  it would not tell.
- Nothing, if there are neither. The file is there then, and empty.

Errors that are only about types are left out, as in the check before a save, which this shares.

The file is parsed as it is on disk, with its own `#include` lines and the `-D` options of the
mount. So a managed file that lacks an `#include` after an edit by hand has errors here, as it
would for the compiler, although saving it in a view would add the line. The errors are worked
out whenever the file is read. Nothing is remembered, so they are never out of date.

### In the mount

- There is an errors file for each `.c` and `.h` file that Ccoup reads: `src/<module>/*`,
  `include/<module>/*` and everything in `src/unmanaged/`. Other paths do not exist. The files are
  read-only.
- `/query/errors` is listed in `/query`, but not in settings directories. The directories of the
  project that lead to such files exist below it. They are listed empty: like the names in
  `/query/prefix`, the files are not listed, as finding their sizes would parse the whole
  project whenever something walks the mount.
- As for views, finding the size of a file makes its text. Reading one parses the file a few times.
  In this project a file takes about 0.1 s on average, and the largest, `c2mir.c`, 1.6 s.
  Other queries wait meanwhile.

### Code

- `ccoup_check_code()` already does the parsing: MIR's messages, a second try without types, and
  the names that nothing declares. It is called with the text on disk and no planned files.
- `ccoup_message_place()` already splits a message and shows its path relative to the project. It
  drops the column, which it has to give too.
- New: a function that makes the text from those two, and the kinds of path in
  `ccoup_virtual_kind()` with their cases in `getattr`, `readdir` and `open`. The callers' buffers
  for the rest of a path have `NAME_MAX` bytes, which is too short for a path in the project.
- Like other generated files, these take `ccoup_query_lock` and refuse Ccoup's own requests.

### Documentation

The lists of paths in `README.md`, `DETAILS.md` and `function_main.c`. Where `DETAILS.md` says that
`ccoup decls` tells what is wrong with an unparsed file, it names this first.

## Acceptance criteria

1. For an unmanaged file with a syntax error, `/query/errors/src/unmanaged/<file>` has the messages
   that `ccoup decls` prints with the same `-D` options, in the same order, with the same lines and
   columns, and paths relative to the project. The same for a file in a subdirectory.
2. For a file that includes a header that is not found, it names the header, and the line of the
   `#include`.
3. For an error in a header of the project, the path in the message is that of the header.
4. A managed file that was given a syntax error by writing to the file itself has the error, with
   the line that it has in the file. The same after mounting again.
5. A file that calls an undeclared function has `<path>:<line>: nothing declares <name>`. A file
   with only a type error, such as `int *p = 3.0;`, is empty.
6. A file without errors is there, and empty. After an error is fixed, the next read is empty;
   after one is made, the next read has it.
7. A file that needs a `-D` option has errors in a mount without it, and none in a mount with it.
8. Every file that a view calls `unparsed` has at least one line in its errors file.
9. Paths that are not a `.c` or `.h` file of the project do not exist: a missing file, a directory
   with `.c` after it, `Makefile`. Opening an errors file for writing fails, and so does making one.
10. `ls /query` has `errors`, and `ls` of a settings directory does not; `/query/users=full/errors`
    does not exist. The tests that check the list of `/query` change with this.
11. `/query/errors/src/unmanaged` is a directory, and listing it gives nothing.
12. A path of more than 255 bytes in the project works.
13. Reading errors changes no file of the project, and nothing in `/query/failed` or `/query/saved`.

## Not included

- `ccoup query <project> errors <file>`. Without a mount, `ccoup decls` prints the same syntax errors.
- Errors in `// ccoup unparsed` lines, or new `// ccoup error` lines in views.
- Type errors. `ccoup deps` prints them. Saves do not check types either.
- The line numbers in `// ccoup error` lines and in the reports of saves. For managed files, they can
  be too low: an error in line 10 of `function_vec_push.c` in the demo is told as line 6, although
  `DETAILS.md` says that they are those in the file. The errors files do not have this fault, so the
  two can differ until it is fixed, which should be a change of its own.

## Open questions

1. Should there also be one file with the errors of the whole project? It would show errors
   that nobody asked about, but has to look at every file, and in this project it would always have
   18 files of MIR that cannot be parsed by themselves. Proposed: not now.
