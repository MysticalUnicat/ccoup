#!/bin/sh
# Checks /query/module/<module>.c and /query/src.c, in a project with two modules.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
p=$work/demo m=$work/mnt
trap 'fusermount3 -u "$m" 2>/dev/null || :; rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; cat "$m"/query/failed/*/reason 2>/dev/null; exit 1; }
cp -r "$here/example/demo" "$p"
mkdir "$m" "$p/src/lib_1" "$p/include/lib_1"
echo 'int one(void) { return 1; }' > "$p/src/lib_1/function_one.c"
echo 'int one(void);' > "$p/include/lib_1/function_one.h"
"$here/ccoup" "$p" "$m"

text() { sed '1s/view [0-9a-f]*:/view:/' "$1"; } # without the id
same() { # same <view> <view> <query>
    text "$m/$1.c" > "$work/a" && text "$m/$2.c" > "$work/b" || fail "read $1 and $2"
    diff -u "$work/b" "$work/a" || fail "$1 is not $2"
    head -n 1 "$work/a" | grep -q "^// ccoup view: $3 (" || fail "first line of $1"
    [ "$(stat -c %s "$m/$1.c")" -eq "$(wc -c < "$m/$1.c")" ] || fail "size of $1"
}
all_same() {
    same query/module/demo src/demo 'module demo'
    same query/module/lib_1 src/lib_1 'module lib_1'
    same query/src src src
}
get() { cat "$m/$1.c" > "$work/v.c" || fail "read $1"; }
save() { cat "$work/v.c" > "$m/$1.c" || fail "save $1"; }
sums() { find "$p/src" "$p/include" -type f -exec cksum {} + | sort; }
refuse() { # refuse <view> <text of the reason>
    before=$(sums)
    ( cat "$work/v.c" > "$m/$1.c" ) 2>/dev/null && fail "saved although: $2"
    [ "$before" = "$(sums)" ] || fail "files changed: $2"
    i=$(sed -n '1s/.*view \([0-9a-f]*\):.*/\1/p' "$work/v.c")
    grep -qF -- "$2" "$m/query/failed/$i/reason" || fail "wrong reason, not: $2"
}

# The same views as the old paths.
all_same
grep -q '^// ccoup demo function vec_push$' "$m/query/module/demo.c" || fail "vec_push is missing"
grep -q 'lib_1' "$m/query/module/demo.c" && fail "another module in demo"
grep -q '^// ccoup lib_1 function one$' "$m/query/src.c" || fail "one is missing"

# They are listed, as there are only so many.
[ "$(ls -A "$m/query" | tr '\n' ' ')" = 'check checked depends_on errors failed module prefix related_to saved src.c with_dep ' ] ||
    fail "ls query: $(ls -A "$m/query")"
[ "$(ls -A "$m/query/module" | tr '\n' ' ')" = 'demo.c lib_1.c ' ] || fail "ls module: $(ls -A "$m/query/module")"
[ -d "$m/query/module" ] && [ -f "$m/query/module/demo.c" ] && [ -f "$m/query/src.c" ] || fail "kinds of file"
mkdir "$m/src/lib_2" "$p/src/not one"
[ "$(ls -A "$m/query/module" | tr '\n' ' ')" = 'demo.c lib_1.c lib_2.c ' ] || fail "ls module after adding one"
rmdir "$p/src/not one"

# What does not exist.
for f in module/none.c module/unmanaged.c module/demo src module/users=full \
    colour=full/src.c colour=full/module/demo.c colour=full/depends_on/vec_push.c; do
    cat "$m/query/$f" > /dev/null 2> "$work/err" && fail "$f exists"
    grep -q 'No such file' "$work/err" || fail "$f: $(cat "$work/err")"
done

# Both can be saved.
get query/module/demo
sed -i 's/vec_pushes++/vec_pushes += 1/' "$work/v.c"; save query/module/demo
grep -q 'vec_pushes += 1' "$p/src/demo/function_vec_push.c" || fail "module/demo.c not saved"
get query/src
sed -i 's/vec_pushes += 1/vec_pushes += 2/; s/return 1;/return 11;/' "$work/v.c"; save query/src
grep -q 'vec_pushes += 2' "$p/src/demo/function_vec_push.c" || fail "src.c not saved"
grep -q 'return 11;' "$p/src/lib_1/function_one.c" || fail "src.c not saved in lib_1"

# The view of a module says where a new declaration goes; that of all does not.
get query/module/demo
echo '// ccoup function fresh
int fresh(void) { return 5; }' >> "$work/v.c"; save query/module/demo
[ -f "$p/src/demo/function_fresh.c" ] && [ -f "$p/include/demo/function_fresh.h" ] || fail "fresh is not in demo"
[ -z "$(find "$p/src/lib_1" "$p/src/lib_2" -name '*fresh*')" ] || fail "fresh is elsewhere"
get query/src
echo '// ccoup function stray
int stray(void) { return 6; }' >> "$work/v.c"
refuse query/src '"// ccoup function stray" does not say which module'
all_same

# A refused save shows the same view as it is now.
get query/module/demo
sed -i 's/vec_pushes += 2/vec_pushes += 3/' "$p/src/demo/function_vec_push.c"
sed -i 's/vec_pushes += 2/vec_pushes += 4/' "$work/v.c"
refuse query/module/demo ''
grep -q 'vec_pushes += 4' "$m/query/failed/$i/yours.c" || fail "yours.c"
text "$m/query/failed/$i/current.c" > "$work/a"
text "$m/src/demo.c" | diff -u - "$work/a" || fail "current.c is another view"
grep -q 'vec_pushes += 3' "$work/a" || fail "current.c is old"
echo "paths: all tests passed"
