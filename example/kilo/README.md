# Kilo, as a Ccoup project

[Kilo](https://github.com/antirez/kilo) is a small text editor by Salvatore Sanfilippo, with
the BSD 2-clause license in `LICENSE`. This is its `kilo.c` at commit `323d93b`, moved to one
declaration per file with `ccoup promote`.

    make && ./kilo <file>       # Ctrl-S saves, Ctrl-Q quits, Ctrl-F searches

    ../../ccoup query . depends_on editorUpdateRow --users=signature

It does the same as the original. What had to be different in the code:

- `E` and `orig_termios` are not static, since several files share them.
- Macros are enums (`hl_type`, `hl_flags`, `kilo_limits`) or a global (`KILO_VERSION`), or are
  written out. `FIND_RESTORE_HL` is a function, `editorFindRestoreHl`.
- `typedef struct erow { ... } erow;` is two declarations, and so is that of `hlcolor`.
- `HLDB` has its size written down, so that other files can use `sizeof`.
- An unused parameter has `(void)unused;` instead of an attribute.
- `_POSIX_C_SOURCE` is defined in the `Makefile`. With it, as in the original, resizing the
  terminal ends the editor, and unsaved changes are lost.
