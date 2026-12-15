#!/bin/sh
# Ccoup is a Ccoup project itself: view it through itself.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
used=$(mktemp)
copy=$(mktemp -d)
work2=$(mktemp -d)
"$here/ccoup" "$here" "$work"
trap 'fusermount3 -u "$work2" 2>/dev/null; rmdir "$work2"; rm -rf "$copy"
fusermount3 -u "$work" 2>/dev/null || umount "$work"; rmdir "$work"; rm -f "$used"' EXIT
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
[ "$(grep '^// ccoup [fgstu]' "$q/buf_.c" | grep -v '^// ccoup view')" = '// ccoup function buf_add
// ccoup function buf_printf
// ccoup function buf_str' ] || fail "buf_ view"
grep -q '^// ccoup unmanaged function c2mir/c2mir.c:' "$q/c2mir_compile.c" && fail "path not relative to src/unmanaged"
grep -q '^// ccoup unmanaged function mir/c2mir/c2mir.c:' "$q/c2mir_compile.c" || fail "c2mir_compile not found"
grep -q '^// ccoup unparsed' "$q/render_view.c" && fail "unrelated unparsed file"

# What uses a managed declaration is what includes its header.
for name in struct_buf function_has_word global_root_fd enum_vkind typedef_parsed_decl_fn; do
    grep -l "^#include .*[\"/]$name.h\"" "$here"/src/managed/* "$here"/include/ccoup/struct_* \
        "$here"/include/ccoup/typedef_* | sed 's,.*/,,; s/_/ /; s/\.[ch]$//' > "$used"
    echo "${name%%_*} ${name#*_}" >> "$used"
    sort -u "$used" -o "$used"
    sed -n 's/^.. ccoup \([a-z]* [a-z_]*\)$/\1/p' "$work/query/depends_on/${name#*_}.c" | sort | diff "$used" - ||
        fail "what uses $name"
done

# Change a copy through its own view: the result has exactly the includes it should.
cp -r "$here/include" "$here/src" "$copy/"
"$here/ccoup" "$copy" "$work2" $flags
v=$work2/query/prefix/buf_str.c
{ sed 's/^static int buf_str(/static int buf_text(/' "$v"
  printf '\n// ccoup function buf_puts\nint buf_puts(const struct buf *b, FILE *f)\n'
  printf '{\n    return fputs(b->data, f) < 0 ? -errno : 0;\n}\n'; } > "$used"
cat "$used" > "$v" || fail "save: $(cat "$work2"/query/failed/*/reason)"
grep -q '"function_buf_text.h"' "$copy"/src/managed/*.[ch] && fail "a caller was changed"
grep -rl '"function_buf_str.h"' "$copy/src/managed" && fail "include of a file that is gone"
sed 's/int buf_text(/int buf_str(/' "$used" > "$used.2"
cat "$used.2" > "$v" || fail "save again"; rm "$used.2"
diff -r -x function_buf_puts.* "$here/include" "$copy/include" || fail "include/ after renaming back"
diff -r -x function_buf_puts.* "$here/src/managed" "$copy/src/managed" || fail "src/ after renaming back"
head -n 8 "$copy/src/managed/function_buf_puts.c" | grep -qx '#include <errno.h>' || fail "includes of buf_puts"
echo "self: all tests passed"
