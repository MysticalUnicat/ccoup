#!/bin/sh
# Checks with_dep, depends_on, related_to and /src/demo.c.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
cp -r "$here/example/demo" "$work/demo"
mkdir "$work/mnt"
p=$work/demo
m=$work/mnt
fail() { echo "FAIL: $*"; exit 1; }

i=$p/include/demo s=$p/src/demo u=$p/src/unmanaged
echo 'enum mode { MODE_A, MODE_B };' > "$i/enum_mode.h"
echo 'typedef enum mode mode_t2;' > "$i/typedef_mode_t2.h"
echo 'struct pair { mode_t2 a; };' > "$i/struct_pair.h"
echo 'int pair(struct pair *p) { return p->a == MODE_B ? lib_sum(p->a) : LIB_OFF; }' > "$s/function_pair.c"
echo 'int pair(struct pair *p);' > "$i/function_pair.h"
echo '/* pair */ static int no_pair(int mode) { struct { int pair; } x = {mode}; return x.pair; }' > "$s/function_no_pair.h"
printf '#include "demo/function_pair.h"\nstatic int broken(void) { return pair(0) + ; }\n' > "$s/function_broken.h"
mkdir "$u/lib"
cat > "$u/lib/lib.h" <<'END'
#pragma once
enum lib_state { LIB_ON, LIB_OFF };
int lib_sum(int x);
END
cat > "$u/lib/lib.c" <<'END'
#include "lib.h"
#include "demo/function_pair.h"
#include "demo/struct_pair.h"
static int helper(int x) { return x; }
int lib_sum(int x)
{
    return helper(x);
}
int lib_pair(void) { struct pair q = {LIB_ON}; return pair(&q); }
END
echo 'static int helper(void) { return 2; } int other(void) { return helper(); }' > "$u/lib/other.c"
echo 'int bad bad; /* pair */' > "$u/lib/bad.c"

# Unmanaged code needs headers that are complete; managed code does not.
for f in typedef_mode_t2 struct_pair function_pair; do
    { echo '#pragma once'; "$here/ccoup" includes "$p" "include/demo/$f.h"; cat "$i/$f.h"; } > "$work/h"
    cp "$work/h" "$i/$f.h"
done

"$here/ccoup" "$p" "$m"
trap 'fusermount3 -u "$m" 2>/dev/null || umount "$m"; rm -rf "$work"' EXIT
check() { # check <path of view> <markers>
    sed -n '2,$ s/^\/\/ ccoup //p' "$m/$1.c" > "$work/got"
    printf '%s\n' "$2" | diff -u - "$work/got" || fail "$1"
    case $1 in
    src) name=src ;;
    src/*) name="module ${1#*/}" ;;
    *) name=$(echo "${1#*/}" | tr / ' ') ;;
    esac
    head -n 1 "$m/$1.c" | grep -q "^// ccoup view [0-9a-f]*: $name (" || fail "first line of $1"
}
[ "$(ls "$m/query" | sort | tr '\n' ' ')" = 'check checked depends_on errors failed module prefix related_to saved src.c with_dep ' ] || fail "ls query"

check query/with_dep/vec_push 'demo struct vec
demo function vec_grow
demo global vec_pushes
demo function vec_push'
check query/depends_on/vec_push 'demo function main
demo function vec_push'
check query/related_to/vec_push 'demo struct vec
demo function vec_grow
demo global vec_pushes
demo function main
demo function vec_push'

# A name in two namespaces, and unmanaged code on either side. Comments, members
# and code in broken files.
check query/with_dep/pair 'demo struct pair
demo enum mode
demo typedef mode_t2
demo function pair
unparsed lib/bad.c
unmanaged function lib/lib.c:5-lib/lib.c:8
unmanaged enum lib/lib.h:2-lib/lib.h:2'
check query/depends_on/pair 'demo struct pair
demo function broken
demo function pair
unparsed lib/bad.c
unmanaged function lib/lib.c:9-lib/lib.c:9'
check query/depends_on/lib_sum 'demo function pair
unmanaged function lib/lib.c:5-lib/lib.c:8'
check query/with_dep/lib_sum 'unmanaged function lib/lib.c:4-lib/lib.c:4
unmanaged function lib/lib.c:5-lib/lib.c:8'
check query/with_dep/lib_pair 'demo struct pair
demo function pair
unmanaged function lib/lib.c:9-lib/lib.c:9
unmanaged enum lib/lib.h:2-lib/lib.h:2'
# Enums are used through their constants, which stand for them.
check query/depends_on/mode 'demo enum mode
demo typedef mode_t2
demo function pair'
check query/depends_on/MODE_A 'demo enum mode
demo typedef mode_t2
demo function pair'
check query/depends_on/lib_state 'demo function pair
unmanaged function lib/lib.c:9-lib/lib.c:9
unmanaged enum lib/lib.h:2-lib/lib.h:2'
for q in VEC_PUSH vec_pus; do
    grep -q '(0 declarations)' "$m/query/with_dep/$q.c" || fail "$q is not a whole name"
done
[ -e "$m/query/with_dep/vec" ] && fail "a view needs .c"
[ -e "$m/query/other/vec.c" ] && fail "unknown query"

# Uses follow changes right away.
echo 'static int no_pair(void) { return pair(0); }' > "$s/function_no_pair.h"
grep -q '^// ccoup demo function no_pair' "$m/query/depends_on/pair.c" || fail "new use"
echo 'typedef int late_t;' > "$i/typedef_late_t.h"
echo 'late_t late(void) { late_t *x = 0; return *x; }' > "$s/function_late.c"
check query/depends_on/late_t 'demo typedef late_t
demo function late'
rm "$s/function_late.c" "$i/typedef_late_t.h" "$s/function_no_pair.h" "$s/function_broken.h"

# Everything managed.
check src/demo 'demo struct pair
demo struct vec
demo enum mode
demo typedef mode_t2
demo function vec_grow
demo global vec_pushes
demo function main
demo function pair
demo function vec_push'
[ "$(ls "$m/src" | grep -c '^demo.c$')" -eq 1 ] || fail "demo.c not listed"
[ -e "$p/src/demo.c" ] && fail "demo.c is in the project"
rm -f "$m/src/demo.c" 2>/dev/null && fail "demo.c can be deleted"

# All of them can be saved, and merged.
edit() { # edit <view> <sed script>
    sed "$2" "$m/$1.c" > "$work/x.c"; cat "$work/x.c" > "$m/$1.c" || fail "save $1"
}
edit src/demo 's/vec_pushes++/vec_pushes += 1/; s/^int vec_pushes;/int vec_pushes = 0;/'
grep -q 'vec_pushes += 1' "$s/function_vec_push.c" || fail "demo.c not saved"
edit query/with_dep/vec_push 's/= 4;/= 4; \/* first *\//; s/: 4;/: 8;/'
grep -q ': 8;' "$s/function_vec_grow.h" || fail "dependency not saved"
cat "$m/query/depends_on/vec_push.c" > "$work/a.c"
sed -i 's/vec_pushes += 1/vec_pushes += 2/' "$s/function_vec_push.c"
sed -i 's/int main(void)/int main()/' "$work/a.c"
( cat "$work/a.c" > "$m/query/depends_on/vec_push.c" ) 2>/dev/null && fail "conflict not seen"
id=$(sed -n '1s/.*view \([0-9a-f]*\):.*/\1/p' "$work/a.c")
head -n 1 "$m/query/failed/$id/current.c" | grep -q ': depends_on vec_push (2 decl' || fail "current.c is another view"
echo "query: all tests passed"
