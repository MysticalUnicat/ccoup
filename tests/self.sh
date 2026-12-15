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

# Each file includes exactly the project headers that declare what it uses.
for f in "$here"/src/managed/*.[ch] "$here"/include/ccoup/*.h; do
    name=$(basename "${f%.*}")
    deps=$("$here/ccoup" deps "$here" "${f#"$here"/}" $flags) || fail "deps of $name"
    echo "$deps" | grep '^unknown' && fail "$name uses unknown names"
    echo "$deps" | grep -v '<' | cut -d' ' -f3 | grep . | sort -u > "$used" || true
    sed -n 's/^#include "\(.*\)"/\1/p' "$f" | grep -vx "ccoup/$name.h" |
        sed 's,^ccoup/,include/&,; s,^\.\./,src/,; s,^function_,src/managed/&,' |
        sort -u | diff - "$used" || fail "includes of $name"
done

cat "$q/buf_.c" > /dev/null # parses all of MIR once
[ "$(grep '^// ccoup [fgstu]' "$q/buf_.c")" = '// ccoup function buf_add
// ccoup function buf_str' ] || fail "buf_ view"
grep -q '^// ccoup unmanaged function c2mir/c2mir.c:' "$q/c2mir_compile.c" && fail "path not relative to src/unmanaged"
grep -q '^// ccoup unmanaged function mir/c2mir/c2mir.c:' "$q/c2mir_compile.c" || fail "c2mir_compile not found"
grep -q '^// ccoup unparsed' "$q/render_prefix.c" && fail "unrelated unparsed file"
echo "self: all tests passed"
