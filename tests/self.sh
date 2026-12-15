#!/bin/sh
# Ccoup is a Ccoup project itself: view it through itself.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
used=$(mktemp)
"$here/ccoup" "$here" "$work"
trap 'fusermount3 -u "$work" 2>/dev/null || umount "$work"; rmdir "$work"; rm -f "$used"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
q=$work/query/prefix

# Managed files are trusted, so check that they hold what their name says.
flags="-D_GNU_SOURCE -DFUSE_USE_VERSION=31" # as in the Makefile
for f in "$here"/src/managed/*.[ch] "$here"/include/ccoup/*.h; do
    name=$(basename "${f%.*}")
    want=$(echo "$name" | sed 's/_/ /')
    got=$("$here/ccoup" decls "$here" "${f#"$here"/}" $flags 2>&1 | cut -d' ' -f1,2)
    [ "$got" = "$want" ] || fail "${f#"$here"/}: $got"
done

# Their #include lines are the ones Ccoup works out, and nothing is unknown.
for f in "$here"/src/managed/*.[ch] "$here"/include/ccoup/*.h; do
    name=${f#"$here"/}
    "$here/ccoup" includes "$here" "$name" $flags > "$used" || fail "includes of $name"
    grep '^#include' "$f" | diff - "$used" || fail "includes of $name"
    "$here/ccoup" deps "$here" "$name" $flags > "$used" || fail "deps of $name"
    grep '^unknown' "$used" && fail "$name uses unknown names"
done

cat "$q/buf_.c" > /dev/null # parses all of MIR once
[ "$(grep '^// ccoup [fgstu]' "$q/buf_.c")" = '// ccoup function buf_add
// ccoup function buf_str' ] || fail "buf_ view"
grep -q '^// ccoup unmanaged function c2mir/c2mir.c:' "$q/c2mir_compile.c" && fail "path not relative to src/unmanaged"
grep -q '^// ccoup unmanaged function mir/c2mir/c2mir.c:' "$q/c2mir_compile.c" || fail "c2mir_compile not found"
grep -q '^// ccoup unparsed' "$q/render_prefix.c" && fail "unrelated unparsed file"
echo "self: all tests passed"
