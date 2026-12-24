#!/bin/sh
# Checks what `ccoup deps` finds that a file uses.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
check() { # check <project> <file> <expected output> [-D...]
    project=$1 file=$2 want=$3
    shift 3
    timeout 20 "$here/ccoup" deps "$project" "$file" "$@" > "$work/got" || fail "$file: exit status"
    printf '%s\n' "$want" | diff -u - "$work/got" || fail "$file"
}

check "$here/example/demo" src/demo/function_vec_push.c "function vec_grow src/demo/function_vec_grow.h
global vec_pushes include/demo/global_vec_pushes.h
struct vec include/demo/struct_vec.h"

p=$work/proj
mkdir -p "$p/include/p" "$p/src/demo"
cat > "$p/include/p/all.h" <<'END'
#pragma once
struct thing { int size; struct inner *in; };
struct inner { int deep; };
union both { int i; float f; };
enum color { RED, GREEN };
enum { PLAIN = 3 };
typedef int number;
typedef void handler(number n);
extern int counter, shadowed, other;
int twice(int n);
static inline int unused(void) { return other; }
#define LIMIT 10
#define HIDDEN counter
#define CALL(x) twice(x)
#define OPTION 1
struct fwd;
END
# One use of each kind.
cat > "$p/uses.c" <<'END'
#include "p/all.h"
number a = LIMIT;
union both b;
struct fwd *opaque;
handler *h;
int c[PLAIN];
int f(void) { return sizeof(struct thing) + RED + counter + twice(1); }
END
check "$p" uses.c "enum PLAIN include/p/all.h
enum color include/p/all.h
function twice include/p/all.h
global counter include/p/all.h
macro LIMIT include/p/all.h
struct fwd include/p/all.h
struct thing include/p/all.h
typedef handler include/p/all.h
typedef number include/p/all.h
union both include/p/all.h"

# Same names, but nothing to do with the declarations.
cat > "$p/local.c" <<'END'
#include "p/all.h"
/* counter */
struct mine { int counter, number; struct mine *next; };
static int own(int thing) { return thing; }
int g(int shadowed)
{
    struct mine m = {.counter = 1};
    int twice = shadowed, color = m.number;
    const char *s = "LIMIT counter";
    { enum color { X }; enum color RED = X; color = RED; }
    goto other;
other:
    return own(twice) + color + s[0];
}
END
timeout 20 "$here/ccoup" deps "$p" local.c > "$work/got" || fail "local.c: exit status"
[ ! -s "$work/got" ] || { cat "$work/got"; fail "local names reported"; }

# Macros: what they expand to is their own business, their arguments are not.
cat > "$p/macros.c" <<'END'
#include "p/all.h"
#ifdef OPTION
int x(void) { return HIDDEN + CALL(shadowed); }
#endif
#if defined(LIMIT) && !defined(NOPE)
int y;
#endif
END
check "$p" macros.c "global shadowed include/p/all.h
macro CALL include/p/all.h
macro HIDDEN include/p/all.h
macro LIMIT include/p/all.h
macro OPTION include/p/all.h"

# Undeclared names.
cat > "$p/unknown.c" <<'END'
struct nowhere *q;
int z(void) { return missing_fn(1) + missing_var; }
END
"$here/ccoup" deps "$p" unknown.c > "$work/got" 2> "$work/err" && fail "errors not reported"
[ "$(cat "$work/got")" = "unknown missing_fn
unknown missing_var
unknown nowhere" ] || { cat "$work/got"; fail "unknown names"; }
grep -q 'unknown.c:2' "$work/err" || fail "no error position"

# System headers, and -D.
printf '#include <limits.h>\n#include <stdio.h>\nchar path[PATH_MAX];\nint n = SIZE;\nvoid p(void) { puts(path); }\n' > "$p/sys.c"
check "$p" sys.c "function puts <stdio.h>
macro PATH_MAX <linux/limits.h>
macro SIZE <command-line>" -DSIZE=4
"$here/ccoup" deps "$p" sys.c SIZE > /dev/null 2>&1 && fail "bad option accepted"

# Headers are also looked for in the current directory.
cp -r "$here/example/demo" "$work/cwd"
printf '#include "include/demo/struct_vec.h"\nint cw_f(struct vec *v) { return (int)v->len; }\n' > "$work/cwd/src/unmanaged/cw.c"
cd "$work/cwd"
check . src/unmanaged/cw.c "struct vec include/demo/struct_vec.h"
echo "deps: all tests passed"
