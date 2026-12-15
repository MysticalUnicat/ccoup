#!/bin/sh
# Ccoup is a Ccoup project itself: view it through itself.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
"$here/ccoup" "$here" "$work"
trap 'fusermount3 -u "$work" 2>/dev/null || umount "$work"; rmdir "$work"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
q=$work/query/prefix

# Managed files are trusted, so check that they hold what their name says.
# (Errors are ignored: FUSE headers want settings that the Makefile gives.)
for f in "$here"/src/managed/*.[ch] "$here"/include/ccoup/*.h; do
    name=$(basename "${f%.*}")
    want=$(echo "$name" | sed 's/_/ /')
    got=$("$here/ccoup" decls "$here" "${f#"$here"/}" 2>/dev/null | cut -d' ' -f1,2)
    [ "$got" = "$want" ] || fail "${f#"$here"/}: $got"
done

cat "$q/buf_.c" > /dev/null # parses all of MIR once
[ "$(grep '^// ccoup [fgstu]' "$q/buf_.c")" = '// ccoup function buf_add
// ccoup function buf_str' ] || fail "buf_ view"
grep -q '^// ccoup unmanaged function c2mir/c2mir.c:' "$q/c2mir_compile.c" && fail "path not relative to src/unmanaged"
grep -q '^// ccoup unmanaged function mir/c2mir/c2mir.c:' "$q/c2mir_compile.c" || fail "c2mir_compile not found"
grep -q '^// ccoup unparsed' "$q/render_prefix.c" && fail "unrelated unparsed file"
echo "self: all tests passed"
