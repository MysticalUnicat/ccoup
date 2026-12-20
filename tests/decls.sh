#!/bin/sh
# Checks what `ccoup decls` finds in C files.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
decls() { timeout 20 "$here/ccoup" decls "$@"; }
check() { # check <project> <file> <expected output>
    decls "$1" "$2" > "$work/got" || fail "$2: exit status"
    printf '%s\n' "$3" | diff -u - "$work/got" || fail "$2"
}

demo=$here/example/demo
check "$demo" src/demo/function_vec_push.c "function vec_push 5-11 definition"
check "$demo" src/demo/function_vec_grow.h "function vec_grow 5-9 definition static"
check "$demo" src/demo/function_main.c "function main 6-14 definition"
check "$demo" src/demo/global_vec_pushes.c "global vec_pushes 3-3 definition"
check "$demo" include/demo/function_vec_push.h "function vec_push 4-4 forward"
check "$demo" include/demo/global_vec_pushes.h "global vec_pushes 3-3 forward"
check "$demo" include/demo/struct_vec.h "struct vec 4-4 definition"
check "$demo" src/unmanaged/hello.c "function say_hello 3-3 definition"

mkdir -p "$work/proj/include/p"
cat > "$work/proj/kinds.c" <<'END'
struct fwd;
struct point {
    int x, y;
} origin = {0, 0}, *where;
union u { int i; float f; };
enum { RED, GREEN };
enum color { BLUE };
typedef struct node { struct node *next; } node_t;
typedef int (*callback)(int);
int a, b[3];
extern int c;
extern int d = 1;
static int e;
int (*fp)(void);
int *f(void);
_Static_assert(1, "ok");
;
/* comment */
static inline node_t *
g(struct point p)
{
    static int local;
    return 0;
}
int old(x) int x; { return x; }
#define MAKE(n) int n(void) { return 0; }
MAKE(made)
END
check "$work/proj" kinds.c "struct fwd 1-1 forward
struct point 2-4 definition
global origin 2-4 definition
global where 2-4 definition
union u 5-5 definition
enum (unnamed) 6-6 definition
enum color 7-7 definition
struct node 8-8 definition
typedef node_t 8-8 definition
typedef callback 9-9 definition
global a 10-10 definition
global b 10-10 definition
global c 11-11 forward
global d 12-12 definition
global e 13-13 definition static
global fp 14-14 definition
function f 15-15 forward
function g 19-24 definition static
function old 25-25 definition
function made 27-27 definition"

# Headers that include each other only stop because of #pragma once.
printf '#pragma once\n#include "p/b.h"\nint in_a;\n' > "$work/proj/include/p/a.h"
printf '#pragma once\n#include "p/a.h"\nint in_b;\n' > "$work/proj/include/p/b.h"
check "$work/proj" include/p/a.h "global in_a 3-3 definition"

# Standard headers parse.
printf '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\nuint8_t v;\n' > "$work/proj/std.c"
check "$work/proj" std.c "global v 5-5 definition"

: > "$work/proj/empty.c"
[ -z "$(decls "$work/proj" empty.c)" ] || fail "empty file"
echo 'int broken(' > "$work/proj/bad.c"
decls "$work/proj" bad.c > /dev/null 2> "$work/err" && fail "syntax error not reported"
grep -q 'bad.c:' "$work/err" || fail "syntax error has no position"
echo '#include "missing.h"' > "$work/proj/miss.c"
decls "$work/proj" miss.c > /dev/null 2>&1 && fail "missing include not reported"
decls "$work/proj" nosuch.c > /dev/null 2>&1 && fail "missing file not reported"

# Headers are also looked for in the current directory.
cp -r "$demo" "$work/cwd"
printf '#include "include/demo/struct_vec.h"\nint cw_f(struct vec *v) { return (int)v->len; }\n' > "$work/cwd/src/unmanaged/cw.c"
cd "$work/cwd"
check . src/unmanaged/cw.c "function cw_f 2-2 definition"
cd /
decls "$work/cwd" src/unmanaged/cw.c > /dev/null 2>&1 && fail "header found from another directory"
echo "decls: all tests passed"
