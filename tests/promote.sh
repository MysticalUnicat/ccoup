#!/bin/sh
# Checks `ccoup promote`.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export TMPDIR="$work/tmp"
mkdir "$TMPDIR"
fail() { echo "FAIL: $*"; exit 1; }
cp -r "$here/example/demo" "$work/demo"
rm -f "$work/demo/demo"
p=$work/demo
u=$p/src/unmanaged
list() { "$here/ccoup" promote "$p" -DLEVEL=3 2>"$work/err" | cut -d' ' -f1,2 > "$work/got"; }
sum() { (cd "$p" && find src include -type f -exec cksum {} + | sort); }
keep() { rm -rf "$work/before"; mkdir "$work/before"; cp -r "$p/src" "$p/include" "$work/before"; }
changes() { # what is different since keep(), as the output has it
    { (cd "$work/before" && find src include -type f); (cd "$p" && find src include -type f); } | sort -u |
        while read -r f; do
            if [ ! -e "$work/before/$f" ]; then echo "new $f"
            elif [ ! -e "$p/$f" ]; then echo "deleted $f"
            elif ! cmp -s "$work/before/$f" "$p/$f"; then echo "changed $f"
            fi
        done
}
listed() { # listed <what>: the output has the files that changed, and only those
    changes | sort > "$work/want"
    sort "$work/out" | diff -u "$work/want" - || fail "$1: the output is not what changed"
}
promote() {
    keep
    "$here/ccoup" promote "$p" "$1" "$2" -DLEVEL=3 > "$work/out" 2> "$work/err" ||
        fail "promote $1 $2: $(cat "$work/err")"
    listed "promote $1 $2"
    make -s -C "$p" CFLAGS='-w -DLEVEL=3 -Werror=implicit-function-declaration' 2> "$work/cc" >&2 ||
        fail "build after $1 $2: $(cat "$work/cc")"
}
refuse() { # refuse <type> <name> <text of the reason>
    before=$(sum)
    "$here/ccoup" promote "$p" "$1" "$2" -DLEVEL=3 2> "$work/err" && fail "$1 $2 promoted"
    grep -qF -- "$3" "$work/err" || fail "reason for $1 $2: $(cat "$work/err")"
    [ "$before" = "$(sum)" ] || fail "files changed although $1 $2 was refused"
}
file() { printf '%s\n' "$2" | diff -u - "$p/$1" || fail "$1"; }

# The header that was written by hand for it is kept.
list; echo 'function say_hello' | diff - "$work/got" || fail "list"
grep -q '^1 of 1 ' "$work/err" || fail "count"
sed -i 's,^void say,/* Greets. */\nvoid say,' "$p/include/demo/function_say_hello.h"
promote function say_hello
file src/unmanaged/hello.c '/* Unmanaged: anything goes here. */
#include <stdio.h>'
file src/demo/function_say_hello.c '// ccoup
#include "demo/function_say_hello.h"
#include <stdio.h>
void say_hello(void) { puts("hello from unmanaged"); }'
file include/demo/function_say_hello.h '// ccoup
#pragma once
/* Greets. */
void say_hello(void);'
grep -qx 'changed src/unmanaged/hello.c' "$work/out" || fail "output: $(cat "$work/out")"
"$p/demo" | grep -q 'hello from' || fail "demo"
list; [ ! -s "$work/got" ] || fail "list after"

cat > "$u/lib.h" <<'END'
#ifndef LIB_H
#define LIB_H
#include <stddef.h>
#define LIB_MAX 4
enum lib_mode { LIB_A, LIB_B };

/* A point. */
struct point { int x, y; };
struct line { struct point a, b; };
typedef struct { int n; } lib_count;
typedef struct both { int n; } both;

// Adds up.
// Really.
int lib_sum(struct line *l);
int lib_max(void);

extern int lib_total;
int lib_late(size_t n);
#endif
END
cat > "$u/lib.c" <<'END'
#include "lib.h"
#include <string.h>

static int half(int x);
int lib_total = LEVEL;
static int hidden;
int pair_a, pair_b;

/* Multiplies.
 * Slowly. */
static int twice(int x)
{
    return half(x) * 4;
}

static int half(int x) { return x / 2; }

int lib_sum(struct line *l)
{
    return twice(l->a.x) + l->b.y + LIB_B + lib_total;
}
int lib_max(void) { return LIB_MAX + hidden; }
#ifdef LEVEL
int maybe(void) { return 1; }
#endif
int lib_late(size_t n) { return (int)(n + strlen("abc")); }
int use_both(both *b) { lib_count c = {b->n}; return c.n; }
#include "part.h"
int after_part(void) { return in_part(); }
END
echo 'static int in_part(void) { return half(8); }' > "$u/part.h"
make -s -C "$p" CFLAGS='-w -DLEVEL=3' 2>/dev/null || fail "the test itself does not build"

list
cat > "$work/want" <<'END'
global lib_total
function half
function lib_late
function use_both
function after_part
enum lib_mode
struct point
typedef lib_count
END
sort "$work/want" | diff - "$(sort "$work/got" > "$work/s"; echo "$work/s")" || fail "list of lib"

# What blocks the rest: twice() only waits for half(), which can be promoted.
diff - "$work/err" <<'END' || fail "what blocks the rest of lib"
8 of 19 unmanaged declarations can be promoted
global hidden src/unmanaged/lib.c:6: a managed global cannot be static (blocks 1)
global pair_a src/unmanaged/lib.c:7: it shares lines with global pair_b
global pair_b src/unmanaged/lib.c:7: it shares lines with global pair_a
function lib_max src/unmanaged/lib.c:22: it uses the macro LIB_MAX from src/unmanaged/lib.h
function maybe src/unmanaged/lib.c:24: there is an #if or the like around or in it
struct both src/unmanaged/lib.h:11: it shares lines with typedef both
typedef both src/unmanaged/lib.h:11: it shares lines with struct both
function in_part src/unmanaged/part.h:1: it uses half, which nothing declares
END

refuse function nothing 'does not define it'
refuse global hidden 'cannot be static'
refuse global pair_a 'shares lines with global pair_b'
refuse function twice 'uses function half, which only src/unmanaged/lib.c has; promote that first'
refuse function lib_max 'uses the macro LIB_MAX from src/unmanaged/lib.h'
refuse function maybe '#if'
refuse struct line 'uses struct point from the same header'
refuse typedef both 'shares lines with struct both'
refuse enumerator LIB_A 'does not define it'

# Prototypes go, their comments move. Unmanaged users get the header.
promote function half
[ -f "$p/src/demo/function_half.h" ] || fail "static function"
grep -q 'static int half' "$u/lib.c" && fail "prototype left"
sed -n 3p "$u/lib.c" | grep -qx '#include "demo/function_half.h"' || fail "include: $(head "$u/lib.c")"
promote function twice
file src/demo/function_twice.h '// ccoup
#pragma once
#include "function_half.h"
/* Multiplies.
 * Slowly. */
static int twice(int x)
{
    return half(x) * 4;
}'
promote struct point
grep -q 'A point' "$u/lib.h" && fail "comment left"
file include/demo/struct_point.h '// ccoup
#pragma once
/* A point. */
struct point { int x, y; };'
sed -n 7p "$u/lib.h" | grep -qx '#include "demo/struct_point.h"' || fail "place in a header: $(cat "$u/lib.h")"
promote struct line
promote enum lib_mode
promote global lib_total
promote function lib_sum
file include/demo/function_lib_sum.h '// ccoup
#pragma once
#include "demo/struct_line.h"
// Adds up.
// Really.
int lib_sum(struct line *l);'
grep -q '"demo/enum_lib_mode.h"' "$p/src/demo/function_lib_sum.c" || fail "includes of lib_sum"
promote function lib_late
promote typedef lib_count

# A name that is managed already, or that a file with errors may define.
echo 'static int half(int x) { return x; }' > "$u/more.h"
refuse function half 'also in src/demo/function_half.h'
printf 'int after_part(int) {\n' > "$u/broken.h"
refuse function after_part 'src/unmanaged/broken.h cannot be parsed by itself, and mentions it'
rm "$u/more.h" "$u/broken.h"

# Something the rules miss is found by trying: the new header and the old one would
# need each other.
cat > "$u/cyc.h" <<'END'
#pragma once
struct cyc { int v; };
int cyc_get(struct cyc *c);
static int cyc_twice(struct cyc *c) { return cyc_get(c) * 2; }
END
printf '#include "cyc.h"\nint cyc_get(struct cyc *c) { return c->v; }\n' > "$u/cyc.c"
refuse function cyc_get 'that would break'
grep -q 'nothing declares cyc_get' "$work/err" || fail "what breaks: $(cat "$work/err")"
promote struct cyc
promote function cyc_get
[ -z "$(ls -A "$TMPDIR")" ] || fail "temporary files left"

# A file with a syntax error is left out, and the rest is as without it.
p=$work/broken u=$p/src/unmanaged
cp -r "$here/example/demo" "$p"
printf 'int bad_before;\nint bad bad;\nint bad_after;\n' > "$u/bad.c"
"$here/ccoup" promote "$p" > "$work/out" 2> "$work/err" || fail "list with a broken file"
echo 'function say_hello src/unmanaged/hello.c:3' | diff - "$work/out" || fail "list with a broken file"
echo '1 of 3 unmanaged declarations can be promoted
src/unmanaged/bad.c cannot be parsed by itself (blocks 2)' | diff - "$work/err" || fail "count with a broken file"
for name in bad_before bad_after; do
    "$here/ccoup" promote "$p" global $name > "$work/out" 2> "$work/err" && fail "$name promoted"
    [ ! -s "$work/out" ] || fail "output for $name"
    echo "cannot promote global $name: src/unmanaged/bad.c cannot be parsed by itself" | diff - "$work/err" ||
        fail "reason for $name"
done
keep
"$here/ccoup" promote "$p" function say_hello > "$work/out" 2> "$work/err" || fail "say_hello next to a broken file"
listed "say_hello next to a broken file" # the header stays as it is
echo 'new src/demo/function_say_hello.c
changed src/demo/function_main.c
changed src/unmanaged/hello.c' | diff - "$work/out" || fail "output next to a broken file"
[ ! -s "$work/err" ] || fail "message next to a broken file"

# Headers are also looked for in the current directory.
p=$work/cwd
cp -r "$here/example/demo" "$p"
printf '#include "include/demo/struct_vec.h"\nint cw_f(struct vec *v) { return (int)v->len; }\n' > "$p/src/unmanaged/cw.c"
(cd "$p" && "$here/ccoup" promote .) > "$work/out" 2> "$work/err" || fail "list from the project"
echo 'function say_hello src/unmanaged/hello.c:3' | diff - "$work/out" || fail "list from the project"
echo '1 of 2 unmanaged declarations can be promoted
function cw_f src/unmanaged/cw.c:2: it uses vec, and Ccoup does not know what to include for that' |
    diff - "$work/err" || fail "count from the project"
(cd "$p" && "$here/ccoup" promote . function cw_f) > "$work/out" 2> "$work/err" && fail "cw_f promoted"
[ ! -s "$work/out" ] || fail "output for cw_f"
echo 'cannot promote function cw_f: it uses vec, and Ccoup does not know what to include for that' |
    diff - "$work/err" || fail "reason for cw_f"

# What blocks the rest is told by cause, with how much waits for it.
p=$work/blocked u=$p/src/unmanaged
mkdir -p "$p/src/one" "$p/include/one" "$u"
cat > "$u/chain.c" <<'END'
static int state;
static int one(void) { return state; }
static int two(void) { return one(); }
int three(void) { return two() + state; }

static int odd(int n);
static int even(int n) { return n ? odd(n - 1) : 1; }
static int odd(int n) { return n ? even(n - 1) : 0; }
int parity(int n) { return odd(n); }

#define LIMIT 3
int limited(void) { return LIMIT + three(); }
int limited_too(void) { return limited(); }
int free_one(void) { return 1; }
int waits_for_free_one(void) { return free_one(); }
static int alone;
END
"$here/ccoup" promote "$p" > "$work/out" 2> "$work/err" || fail "list of chain"
echo 'function free_one src/unmanaged/chain.c:14' | diff - "$work/out" || fail "list of chain"
diff - "$work/err" <<'END' || fail "what blocks the rest of chain"
1 of 12 unmanaged declarations can be promoted
global state src/unmanaged/chain.c:1: a managed global cannot be static (blocks 5)
function even src/unmanaged/chain.c:7, function odd src/unmanaged/chain.c:8: they need each other (blocks 1)
function limited src/unmanaged/chain.c:12: it uses the macro LIMIT from src/unmanaged/chain.c (blocks 1)
global alone src/unmanaged/chain.c:16: a managed global cannot be static
END

# Everything at once. The rest is told with why, also what only the trial run refuses, and
# that keeps nothing else from moving.
cat > "$u/table.c" <<'END'
int table[] = {1, 2};
int table_size(void) { return sizeof table / sizeof *table; }
/* After it. */
int last_one(void) { return waits_for_free_one(); }
int waits_for_free_one(void);
END
echo 'int bad bad;' > "$u/bad.c"
cat > "$u/gone.h" <<'END'
#pragma once
struct late { int n; };
END
cp "$here/example/demo/Makefile" "$p/Makefile"
printf 'int main(void) { return 0; }\n' > "$u/main.c"
keep
"$here/ccoup" promote "$p" --all > "$work/out" 2> "$work/err" || fail "all: $(cat "$work/err")"
listed "all"
[ "$(sort "$work/out" | uniq -d)" = '' ] || fail "a file twice"
for f in src/one/function_free_one.c include/one/function_waits_for_free_one.h src/one/function_last_one.c \
    src/one/function_main.c include/one/struct_late.h; do
    grep -qx "new $f" "$work/out" || fail "all: no $f in $(cat "$work/out")"
done
diff - "$work/err" <<'END' || fail "what is left after all"
promoted 5 of 17 unmanaged declarations
global state src/unmanaged/chain.c:2: a managed global cannot be static (blocks 5)
function even src/unmanaged/chain.c:8, function odd src/unmanaged/chain.c:9: they need each other (blocks 1)
function limited src/unmanaged/chain.c:13: it uses the macro LIMIT from src/unmanaged/chain.c (blocks 1)
global table src/unmanaged/table.c:2: that would break src/unmanaged/table.c: line 3: sizeof of incomplete type requested (blocks 1)
src/unmanaged/bad.c cannot be parsed by itself
global alone src/unmanaged/chain.c:15: a managed global cannot be static
END
rm "$u/bad.c"
make -s -C "$p" CFLAGS='-w -Werror=implicit-function-declaration' 2> "$work/cc" >&2 || fail "build after all: $(cat "$work/cc")"

# There is nothing more to do then.
before=$(sum)
"$here/ccoup" promote "$p" --all one > "$work/out" 2> "$work/err" || fail "all again"
[ ! -s "$work/out" ] && [ "$before" = "$(sum)" ] || fail "changes by all again: $(cat "$work/out")"
grep -qx 'promoted 0 of 12 unmanaged declarations' "$work/err" || fail "count of all again: $(cat "$work/err")"

# It has to be known where to.
mkdir "$p/src/two"
echo 'int more(void) { return 2; }' > "$u/more.c"
before=$(sum)
for m in '' three unmanaged; do
    want="no module $m"
    [ -n "$m" ] || want='say which module'
    status=0
    "$here/ccoup" promote "$p" --all $m > "$work/out" 2> "$work/err" || status=$?
    [ $status = 1 ] && [ ! -s "$work/out" ] && [ "$before" = "$(sum)" ] || fail "all to module '$m'"
    grep -q "$want" "$work/err" ||
        fail "message for module '$m': $(cat "$work/err")"
done
"$here/ccoup" promote --all "$p" two > /dev/null 2>&1 || fail "all to a module"
[ -f "$p/src/two/function_more.c" ] || fail "all to another module"
for args in "$p --all function half" "$p function half --all" "$p one two --all"; do
    status=0
    "$here/ccoup" promote $args > /dev/null 2>&1 || status=$?
    [ $status = 2 ] || fail "wrong usage of --all: $args"
done
"$here/ccoup" query "$p" src --all 2> /dev/null && fail "query --all"

# If a file cannot be written, it stops there. What was done before is told.
printf 'static int st(void) { return 1; }\nint nw(void) { return st(); }\nint nw2(void) { return 1; }\n' > "$u/nw.c"
if [ "$(id -u)" != 0 ]; then
    keep
    chmod a-w "$p/include/two"
    status=0
    "$here/ccoup" promote "$p" --all two > "$work/out" 2> "$work/err" || status=$?
    chmod u+w "$p/include/two"
    [ $status = 1 ] || fail "status $status for a file that cannot be written"
    echo 'new src/two/function_st.h' | grep -qxf - "$work/out" || fail "output before an error: $(cat "$work/out")"
    listed "all with an error"
    printf 'cannot promote function nw: Permission denied\npromoted 1 of 15 unmanaged declarations\n' |
        diff - "$work/err" || fail "messages for a file that cannot be written"
fi

# all <what>: promotes everything in $u, and compares standard error with standard input
all() {
    "$here/ccoup" promote "$p" --all > "$work/out" 2> "$work/err" || fail "$1: $(cat "$work/err")"
    diff - "$work/err" || fail "$1"
}
small() { # small <name>: an empty project
    p=$work/$1 u=$p/src/unmanaged
    mkdir -p "$p/src/one" "$p/include/one" "$u"
}

# What comes before the thing it needs is promoted in another round.
small rounds
printf 'static int hid(void);\nint early(void) { return hid(); }\nstatic int hid(void) { return 1; }\n' > "$u/a.c"
echo 'promoted 2 of 2 unmanaged declarations' | all "rounds"

# A file that cannot be parsed is told once, with all that it mentions.
small mentions
printf 'int a1(void) { return 1; }\nint a2(void) { return 2; }\nint a3(void) { return a1(); }\nint a4(void) { return 4; }\n' > "$u/good.c"
printf 'int b(void) { return a1() + a2(); }\nint bad bad;\n' > "$u/bad.c"
printf 'int bad a2;\n' > "$u/worse.c"
all "a file that mentions others" <<'END'
promoted 1 of 5 unmanaged declarations
src/unmanaged/bad.c cannot be parsed by itself (blocks 4)
src/unmanaged/worse.c cannot be parsed by itself (blocks 1)
END

# Declarations in a circle are no cause if one of them has another reason.
small circle
printf '#define LIMIT 3\nstatic int q(int n);\nstatic int p(int n) { return q(n); }\nstatic int q(int n) { return n ? p(n - 1) : LIMIT; }\n' > "$u/a.c"
all "a circle with another reason" <<'END'
promoted 0 of 2 unmanaged declarations
function q src/unmanaged/a.c:4: it uses the macro LIMIT from src/unmanaged/a.c (blocks 1)
END

# A static function is in a header, so every file that uses it would have a variable of its own.
small counter
cat > "$u/a.c" <<'END'
static int next_id(void) { static int n; return ++n; }
int a1(void) { return next_id(); }
static int fine(void) { /* not static */ return "static"[0]; }
int a2(void) { static int n; return ++n + fine(); }
END
all "a static variable" <<'END'
promoted 2 of 4 unmanaged declarations
function next_id src/unmanaged/a.c:2: it has a static variable, and each file that uses it would get its own (blocks 1)
END

p=$work/cwd
for args in "$p function" "$p function half x" "$p half" ""; do
    "$here/ccoup" promote $args 2>/dev/null && fail "wrong usage accepted: $args"
done
echo "promote: all tests passed"
