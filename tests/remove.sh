#!/bin/sh
# Checks what happens to the declaration a depends_on view is about when it is
# left out, which is also how a name is replaced everywhere.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
p=$work/demo m=$work/mnt
cp -r "$here/example/demo" "$p"; mkdir "$m"
rm -f "$p/demo"
echo 'void um(struct vec *v) { um_old(v); }
/* keep */
void um_old(struct vec *v) { vec_push(v, 1); }
int after;' > "$p/src/unmanaged/um.c"
sed -i '1i #include "demo/struct_vec.h"\n#include "demo/function_vec_push.h"\nvoid um_old(struct vec *);' "$p/src/unmanaged/um.c"
"$here/ccoup" "$p" "$m"
trap 'fusermount3 -u "$m" 2>/dev/null || umount "$m"; rm -rf "$work"' EXIT
q=$m/query
fail() { echo "FAIL: $*"; cat "$q"/failed/*/reason 2>/dev/null; exit 1; }
get() { cat "$q/$1.c" > "$work/v.c"; }
put() { cat "$work/v.c" > "$q/$1.c" || fail "save $1"; }
sum() { (cd "$p" && find src include -type f -exec cksum {} + | sort); }
cut_block() { sed -i "/^\/\/ ccoup $1\$/,/^}/d" "$work/v.c"; } # and its text

# Replacing the name everywhere renames it. A hand-written #include and the
# comment in the header stay, and the same copy can be changed again.
echo '#define LIB 1' > "$p/include/lib.h"
sed -i '2i #include <lib.h>' "$p/src/demo/function_vec_push.c"
sed -i 's,^void vec_push,/* Adds one. */\n&,' "$p/include/demo/function_vec_push.h"
get depends_on/vec_push; sed -i 's/vec_push/vec_tmp/g' "$work/v.c"; put depends_on/vec_push
sed -i 's/vec_tmp/vec_push/g' "$work/v.c"; put depends_on/vec_push # sorts includes
before=$(sum)
get depends_on/vec_push; cp "$work/v.c" "$work/first.c"
sed -i 's/\bvec_push\b/vec_append/g' "$work/v.c"; put depends_on/vec_push
for f in src/demo/function_vec_push.c include/demo/function_vec_push.h; do
    [ ! -e "$p/$f" ] || fail "$f is still there"
done
grep -q '<lib.h>' "$p/src/demo/function_vec_append.c" || fail "include lost"
grep -q 'Adds one' "$p/include/demo/function_vec_append.h" || fail "comment in the header lost"
grep -q 'demo/function_vec_append.h' "$p/src/demo/function_main.c" || fail "caller's include"
make -s -C "$p" 2> "$work/cc" >&2 && fail "um.c should need its include changed"
sed -i 's/\bvec_append\b/vec_add/g' "$work/v.c"; put depends_on/vec_push
[ ! -e "$p/src/demo/function_vec_append.c" ] && [ -f "$p/src/demo/function_vec_add.c" ] || fail "renamed twice"
cp "$work/first.c" "$work/v.c"; put depends_on/vec_push
[ "$before" = "$(sum)" ] || fail "renamed back: $(cd "$p" && diff -r "$here/example/demo/src" src)"

# Leaving it out removes it, and only it. Putting it back undoes that.
get depends_on/vec_push; cp "$work/v.c" "$work/first.c"
cut_block 'demo function vec_push'; put depends_on/vec_push
[ ! -e "$p/src/demo/function_vec_push.c" ] && [ ! -e "$p/include/demo/function_vec_push.h" ] || fail "not removed"
[ -f "$p/src/demo/function_main.c" ] || fail "user removed"
put depends_on/vec_push
cp "$work/first.c" "$work/v.c"; put depends_on/vec_push
[ "$before" = "$(sum)" ] || fail "not put back: $(cd "$p"; grep -rn include src/demo include/demo)"
get depends_on/vec_push; cut_block 'demo function main'; put depends_on/vec_push
[ "$before" = "$(sum)" ] || fail "something that the view is not about was removed"

# A save in pieces, which closes the file after each.
get depends_on/vec_push
{ head -n 1 "$work/v.c"; tail -n +2 "$work/v.c"; } > "$q/depends_on/vec_push.c" || fail "pieces"
[ "$before" = "$(sum)" ] || fail "a save in pieces changed something"
: > "$q/depends_on/vec_push.c"
[ "$before" = "$(sum)" ] || fail "emptying removed something"

# Not if someone made a new one in the meantime.
get depends_on/vec_push; cp "$work/v.c" "$work/first.c"
cut_block 'demo function vec_push'; put depends_on/vec_push
echo 'void vec_push(void) {}' > "$p/src/demo/function_vec_push.c"
( cat "$work/first.c" > "$q/depends_on/vec_push.c" ) 2>/dev/null && fail "overwrote a new one"
grep -q "vec_push was removed, and there is a new one" "$q"/failed/*/reason || fail "wrong reason"
rm "$p/src/demo/function_vec_push.c"
cat "$work/v.c" > "$q/depends_on/vec_push.c" || fail "save without it again"
cp "$work/first.c" "$work/v.c"; put depends_on/vec_push

# Other views leave alone what is missing.
for t in prefix with_dep related_to; do
    get $t/vec_grow; cut_block 'demo function vec_grow'; put $t/vec_grow
    [ -f "$p/src/demo/function_vec_grow.h" ] || fail "removed by $t"
done

# Unmanaged code: the lines go, and come back.
cp "$p/src/unmanaged/um.c" "$work/um.c"
get depends_on/um_old; cp "$work/v.c" "$work/first.c"
cut_block 'unmanaged function um.c:6-um.c:6'; put depends_on/um_old
put depends_on/um_old # twice is fine
sed 6d "$work/um.c" | diff - "$p/src/unmanaged/um.c" || fail "unmanaged not removed"
cp "$work/first.c" "$work/v.c"; put depends_on/um_old
diff "$work/um.c" "$p/src/unmanaged/um.c" || fail "unmanaged not put back"

# A static one in a header, and a type.
get depends_on/vec_grow; sed -i 's/\bvec_grow\b/vec_more/g' "$work/v.c"; put depends_on/vec_grow
[ -f "$p/src/demo/function_vec_more.h" ] && [ ! -e "$p/src/demo/function_vec_grow.h" ] || fail "static"
get depends_on/vec; sed -i 's/\bstruct vec\b/struct vector/g' "$work/v.c"; put depends_on/vec
[ -f "$p/include/demo/struct_vector.h" ] && [ ! -e "$p/include/demo/struct_vec.h" ] || fail "struct"
echo "remove: all tests passed"
