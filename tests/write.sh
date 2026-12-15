#!/bin/sh
# Saves edited views of a copy of example/demo and checks the files.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
cp -r "$here/example/demo" "$work/demo"
mkdir "$work/mnt" "$work/mnt2"
"$here/ccoup" "$work/demo" "$work/mnt" -DFROM_MAKEFILE
trap 'fusermount3 -u "$work/mnt2" 2>/dev/null || :
fusermount3 -u "$work/mnt" 2>/dev/null || umount "$work/mnt"; rm -rf "$work"' EXIT
p=$work/demo
v=$work/mnt/query/prefix
x=$work/mnt/query/failed
fail() { echo "FAIL: $*"; tail -n 5 "$x"/*/reason 2>/dev/null; exit 1; }

get() { cat "$v/$1.c" > "$work/$1.${2:-c}"; }        # get <prefix> [<copy>]
put() { cat "$work/$1.${2:-c}" > "$v/$1.c"; }
id() { sed -n '1s/.*view \([0-9a-f]*\):.*/\1/p' "$work/$1.${2:-c}"; }
bad() { # bad <prefix> <text in the reason> [<copy>]
    before=$(cd "$p" && find . -type f -exec cksum {} + | sort)
    ( put "$1" "${3:-c}" ) 2>/dev/null && fail "saved although: $2"
    [ "$before" = "$(cd "$p" && find . -type f -exec cksum {} + | sort)" ] ||
        fail "files changed although: $2"
    i=$(id "$1" "${3:-c}")
    if [ -z "$i" ]; then # the failed save has an id of its own
        i=$(cd "$x" && grep -l -- "$2" */reason); i=${i%/reason}
    fi
    grep -q -- "$2" "$x/$i/reason" || fail "wrong reason, not: $2"
}
file() { # file <path> <expected text>
    printf '%s\n' "$2" | diff -u - "$p/$1" || fail "$1"
}
gone() { for f; do [ ! -e "$p/$f" ] || fail "$f still exists"; done; }
block() { printf '\n// ccoup %s\n%s\n' "$2" "$3" >> "$work/$1.c"; } # at the end

# Saving a view as it is changes nothing, not even times.
touch -d '2001-01-01' "$p"/src/*/* "$p"/include/*/*
get vec; put vec
[ -z "$(find "$p" -type f -newermt 2002-01-01 ! -name Makefile)" ] || fail "unchanged files written"
[ "$(stat -c %Y "$v/vec.c")" = "$(date -d 2001-01-01 +%s)" ] || fail "time of a view"

# Edit a body. Includes follow the code. The same copy can be saved again.
chmod 600 "$p/src/managed/function_vec_push.c"
get vec_
sed -i 's/vec_pushes++;/vec_pushes += (int)strlen("x");/' "$work/vec_.c"; put vec_
file src/managed/function_vec_push.c '// ccoup
#include "demo/function_vec_push.h"
#include <string.h>
#include "demo/global_vec_pushes.h"
#include "demo/struct_vec.h"
#include "function_vec_grow.h"
void vec_push(struct vec *v, int x)
{
    if (v->len == v->cap)
        vec_grow(v);
    v->data[v->len++] = x;
    vec_pushes += (int)strlen("x");
}'
[ "$(stat -c %a "$p/src/managed/function_vec_push.c")" = 600 ] || fail "permissions lost"
sed -i 's/(int)strlen("x")/1/' "$work/vec_.c"; put vec_
grep -q 'string.h' "$p/src/managed/function_vec_push.c" && fail "unneeded include left"
make -s -C "$p" >/dev/null 2>&1 && "$p/demo" | grep -q 'pushes=10' || fail "demo broken"

# 1. A new signature goes to the header, which keeps its comment.
sed -i 's,^void vec_push,/* Adds x. */\nvoid vec_push,' "$p/include/demo/function_vec_push.h"
sed -i 's/void vec_push(struct vec \*v, int x)/void vec_push(struct vec *v,\n              int x, size_t n)/' "$work/vec_.c"; put vec_
file include/demo/function_vec_push.h '// ccoup
#pragma once
#include <stddef.h>
#include "demo/struct_vec.h"
/* Adds x. */
void vec_push(struct vec *v,
              int x, size_t n);'
sed -i 's/^int vec_pushes;/long vec_pushes = 0;/' "$work/vec_.c"; put vec_
grep -qx 'extern long vec_pushes;' "$p/include/demo/global_vec_pushes.h" || fail "global header"

# 2. New declarations can use each other, whatever the order.
block vec_ 'function vec_pop' 'int vec_pop(struct vec *v)
{
    return vec_last(v) + VEC_B + (int)sizeof(struct vec_x);
}'
block vec_ 'function vec_last' 'static int vec_last(struct vec *v) { return v->data[--v->len]; }'
block vec_ 'enum vec_e' 'enum vec_e { VEC_A, VEC_B };'
block vec_ 'struct vec_x' 'struct vec_x { vec_t v; };'
block vec_ 'typedef vec_t' 'typedef struct vec vec_t;'
block vec_ 'global vec_g' 'const char vec_g[] = "{;";'
put vec_
file src/managed/function_vec_pop.c '// ccoup
#include "demo/function_vec_pop.h"
#include "demo/enum_vec_e.h"
#include "demo/struct_vec.h"
#include "demo/struct_vec_x.h"
#include "function_vec_last.h"
int vec_pop(struct vec *v)
{
    return vec_last(v) + VEC_B + (int)sizeof(struct vec_x);
}'
file include/demo/function_vec_pop.h '// ccoup
#pragma once
#include "demo/struct_vec.h"
int vec_pop(struct vec *v);'
file include/demo/struct_vec_x.h '// ccoup
#pragma once
#include "demo/typedef_vec_t.h"
struct vec_x { vec_t v; };'
file include/demo/global_vec_g.h '// ccoup
#pragma once
extern const char vec_g[];'
[ -f "$p/src/managed/function_vec_last.h" ] || fail "static function"
gone include/demo/function_vec_last.h
grep -q error "$v/vec_.c" && fail "errors in good code"
cp "$work/vec_.c" "$work/vec_.good"
block vec_ 'function vec_pop' 'int vec_pop(void) { return 1; }'
bad vec_ 'is there twice'
get say; block say 'function vec_pop' 'int vec_pop(void) { return 1; }'
bad say 'already exists'

# 3. What is missing from the text stays.
head -n 1 "$work/vec_.good" > "$work/vec_.c"; put vec_
[ -f "$p/src/managed/function_vec_pop.c" ] || fail "deleted by leaving out"
cp "$work/vec_.good" "$work/vec_.c"; put vec_

# 4. The name in the code counts. Callers are not changed, other than includes.
sed -i 's/vec_last(struct vec/vec_end(struct vec/; s/int vec_pop(/int vec_take(/' "$work/vec_.c"; put vec_
gone src/managed/function_vec_last.h src/managed/function_vec_pop.c include/demo/function_vec_pop.h
grep -q 'int vec_end' "$p/src/managed/function_vec_end.h" || fail "rename of static"
grep -q '^int vec_take(struct vec \*v);' "$p/include/demo/function_vec_take.h" || fail "rename header"
head -n 2 "$p/src/managed/function_vec_take.c" | grep -q function_vec_take.h || fail "own header"
grep -q 'return vec_last(v)' "$p/src/managed/function_vec_take.c" || fail "caller changed"
grep -qx '// ccoup error nothing declares vec_last' "$v/vec_.c" || fail "caller not reported"
sed -i 's/return vec_last/return vec_end/' "$work/vec_.c"; put vec_    # still the old markers
grep -q 'function_vec_end.h' "$p/src/managed/function_vec_take.c" || fail "save after rename"
grep -q 'ccoup error' "$v/vec_.c" && fail "error stays"

# 5. Static or not decides about the place, and the includes of others follow.
sed -i 's/^static int vec_end/int vec_end/' "$work/vec_.c"; put vec_
gone src/managed/function_vec_end.h
[ -f "$p/src/managed/function_vec_end.c" ] && [ -f "$p/include/demo/function_vec_end.h" ] || fail "now not static"
grep -q '"demo/function_vec_end.h"' "$p/src/managed/function_vec_take.c" || fail "include of moved"
sed -i 's/^int vec_end/static int vec_end/' "$work/vec_.c"; put vec_
gone src/managed/function_vec_end.c include/demo/function_vec_end.h
grep -q '"function_vec_end.h"' "$p/src/managed/function_vec_take.c" || fail "include of moved back"

# 6. Unmanaged code replaces its lines, and the other blocks still fit.
printf 'int um_a;\nint between;\n\nint um_b(void)\n{\n    return 1;\n}\nint um_c;\n' > "$p/src/unmanaged/um.c"
get um
sed -i 's/^int um_a;/int um_a;\nint um_a2;/; s/return 1/return 2/' "$work/um.c"; put um
sed -i 's/^int um_c;/int um_c = 3;/; s/^int um_a;/\/* um *\/\nint um_a;/' "$work/um.c"; put um
file src/unmanaged/um.c '/* um */
int um_a;
int um_a2;
int between;

int um_b(void)
{
    return 2;
}
int um_c = 3;'
echo 'int later;' >> "$p/src/unmanaged/um.c"
sed -i 's/um_c = 3/um_c = 4/' "$work/um.c"; bad um 'src/unmanaged/um.c has changed'
printf 'int two_a; int two_b(void)\n{ return 0; }\n' > "$p/src/unmanaged/two.c"
get two; sed -i 's/return 0/return 1/' "$work/two.c"; bad two 'shares lines'
rm "$p/src/unmanaged/two.c"

# 7. Code with errors is saved, with its old includes, and shows the errors.
sed -i 's/^    vec_pushes += 1;/    vec_pushes += ;/' "$work/vec_.c"; put vec_
grep -q 'vec_pushes += ;' "$p/src/managed/function_vec_push.c" || fail "broken code not saved"
grep -q 'global_vec_pushes.h' "$p/src/managed/function_vec_push.c" || fail "include lost"
grep -A1 -x '// ccoup function vec_push' "$v/vec_.c" | grep -q '// ccoup error line 7: ' || { grep error "$v/vec_.c"; fail "error not shown"; }
get vec_ again; put vec_ again
grep -q 'ccoup error' "$p/src/managed/function_vec_push.c" && fail "error line saved"
sed -i 's/vec_pushes += ;/vec_pushes += 1;/' "$work/vec_.c"
bad_id=$(id vec_)
put vec_ || fail "a save that changed nothing made another view old"
grep -q 'ccoup error' "$v/vec_.c" && fail "error stays after fix"
[ ! -e "$x/$bad_id" ] || fail "failed entry stays"
sed -i 's/long vec_pushes = 0;/long vec_pushes = ;/' "$work/vec_.c"; put vec_
grep -qx 'extern long vec_pushes;' "$p/include/demo/global_vec_pushes.h" || fail "header lost"
sed -i 's/long vec_pushes = ;/int vec_pushes;/' "$work/vec_.c"; put vec_

# Two views of the same code: the first to save wins, the other can be merged.
get vec_ one; get vec_ two; get vec three; get say other
sed -i 's/vec_pushes += 1;/vec_pushes += 2;/' "$work/vec_.one"; put vec_ one
sed -i 's/^int vec_pushes;/int vec_pushes = 5;/' "$work/vec_.two"
bad vec_ 'function_vec_push.c has changed' two
bad vec 'function_vec_push.c has changed' three
put say other || fail "a view of other files is refused"
f=$x/$(id vec_ two)
cmp "$f/yours.c" "$work/vec_.two" || fail yours.c
[ "$(ls "$f" | tr '\n' ' ')" = 'base.c current.c reason yours.c ' ] || fail "files of a failed save"
( echo > "$f/yours.c" ) 2>/dev/null && fail "failed save writable"
cat "$f/base.c" > "$work/base"; cat "$f/current.c" > "$work/current"
git merge-file -p "$work/vec_.two" "$work/base" "$work/current" > "$work/vec_.two2" || fail "merge"
put vec_ two2
grep -q 'vec_pushes += 2' "$p/src/managed/function_vec_push.c" || fail "merge lost theirs"
grep -q 'vec_pushes = 5' "$p/src/managed/global_vec_pushes.c" || fail "merge lost ours"
put vec_ two2 || fail "merged view saved again"
printf '<<<<<<< a\n=======\n>>>>>>> b\n' >> "$work/vec_.two2"
bad vec_ 'left over from a merge' two2

# Include lines are no reason to refuse.
get vec_; sed -i '2i #include <stdlib.h>' "$p/src/managed/function_vec_push.c"
sed -i 's/vec_pushes += 2;/vec_pushes += 3;/' "$work/vec_.c"; put vec_
grep -q stdlib "$p/src/managed/function_vec_push.c" && fail "include not worked out again"
printf 'void lib_f(void);\n' > "$p/include/lib.h"
sed -i '2i #include <lib.h>' "$p/src/managed/function_vec_push.c"
sed -i 's/vec_pushes += 3;/vec_pushes += 1; lib_f();/' "$work/vec_.c"; put vec_
grep -q '<lib.h>' "$p/src/managed/function_vec_push.c" || fail "foreign include lost"

# What makes no sense is refused as a whole.
try() { # try <reason> <sed script>
    get vec_; sed -i "$2" "$work/vec_.c"; bad vec_ "$1"
}
try 'more than one definition' 's/^int vec_pushes.*/&\nint vec_more(void) { return 1; }/'
try 'no definition' 's/^int vec_pushes.*/extern int vec_pushes;/'
try 'cannot be static' 's/^int vec_pushes/static &/'
try 'no managed file for a union' 's/^enum vec_e .*/union vec_e { int a; };/'
try 'means nothing' 's/^.. ccoup enum vec_e/\/\/ ccoup enmu vec_e/'
try 'code under no' '2i int stray;'
try 'already exists' 's/vec_take(/vec_push(/'
get vec_; sed -i 1d "$work/vec_.c"; bad vec_ 'first line is not that of a view'
get vec_; sed -i '1s/view ......../view 01234567/' "$work/vec_.c"; bad vec_ 'too long ago'
cat "$x/01234567/current.c" | grep -q 'vec_take' || fail "current.c for an unknown id"
get vec_; sed -i 's/^int vec_pushes.*/int vec_pushes = 9;/; s/vec_take(/1(/' "$work/vec_.c"
put vec_ || fail "code without a name that can be found"
get vec_; sed -i 's/\b1(struct/vec_take(struct/' "$work/vec_.c"; put vec_

# Odd ways to write.
get vec_; before=$(cat "$p/src/managed/global_vec_pushes.c")
: > "$v/vec_.c" || fail "emptying"
[ "$before" = "$(cat "$p/src/managed/global_vec_pushes.c")" ] || fail "emptying changed a file"
sed -i 's/^int vec_pushes.*/int vec_pushes = 10;/' "$work/vec_.c"
dd if="$work/vec_.c" of="$v/vec_.c" bs=7 2>/dev/null || fail "small writes"
sed -i 's/^int vec_pushes.*/int vec_pushes = 11;/' "$work/vec_.c"
dd if="$work/vec_.c" of="$v/vec_.c" bs=100 conv=fsync 2>/dev/null || fail "fsync"
grep -q '= 11;' "$p/src/managed/global_vec_pushes.c" || fail "fsync not saved"
python3 - "$v/vec_.c" <<'END' || fail "read and write through one file"
import sys
with open(sys.argv[1], 'r+') as f:
    s = f.read().replace('vec_pushes = 11;', 'vec_pushes = 2;')
    f.seek(0); f.write(s); f.truncate()
END
grep -q '= 2;' "$p/src/managed/global_vec_pushes.c" || fail "r+ not saved"
printf '\n// ccoup global vec_app\nint vec_app;\n' >> "$v/vec_.c" || fail append
[ -f "$p/include/demo/global_vec_app.h" ] || fail "append not saved"

chmod u+w "$v/vec_.c" && touch "$v/vec_.c" || fail "chmod or touch of a view"

# Old views are forgotten.
get vec_; i=0
while [ $i -lt 500 ]; do head -c 1 "$v/nothing.c" >/dev/null; i=$((i + 1)); done
sed -i 's/vec_app;/vec_app = 1;/' "$work/vec_.c"; bad vec_ 'too long ago'

# -D options count, and a project without headers gets its directory.
get vec_; block vec_ 'function vec_d' 'int vec_d(void) { return FROM_MAKEFILE; }'; put vec_
grep -q 'ccoup error' "$v/vec_.c" && { grep error "$v/vec_.c"; fail "-D not used"; }
[ -z "$(find "$p" -name '*.ccoup-new')" ] || fail "temporary files left"


# New headers need a place: the directory there is, or one named after the project.
mkdir -p "$work/fresh/src/managed"
"$here/ccoup" "$work/fresh" "$work/mnt2"
get2() { cat "$work/mnt2/query/prefix/f.c" > "$work/f.c"; }
get2; block f 'function f' 'int f(void) { return 0; }'
cat "$work/f.c" > "$work/mnt2/query/prefix/f.c" || fail "first declaration"
[ -f "$work/fresh/include/fresh/function_f.h" ] || fail "first header"
mkdir "$work/fresh/include/lib1" "$work/fresh/include/lib2"
mv "$work/fresh/include/fresh" "$work/fresh/include/lib3"
get2; block f 'function f2' 'int f2(void) { return 0; }'
( cat "$work/f.c" > "$work/mnt2/query/prefix/f.c" ) 2>/dev/null && fail "guessed a directory"
fusermount3 -u "$work/mnt2"

# Many at once.
pids=
for i in 1 2 3 4 5 6; do
    (
        get "par$i"; n=0
        block "par$i" "function par${i}_f" "int par${i}_f(void) { return 0; }"
        while [ $n -lt 10 ]; do
            n=$((n + 1))
            sed -i "s/return .*;/return $n;/" "$work/par$i.c"; put "par$i"
            cat "$v/par.c" "$x"/*/reason >/dev/null || exit 1
        done
        grep -q 'return 10;' "$p/src/managed/function_par${i}_f.c"
    ) & pids="$pids $!"
done
for j in $pids; do wait "$j" || fail "saves at once"; done
echo "write-back tests passed"
