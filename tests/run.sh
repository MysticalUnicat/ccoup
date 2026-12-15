#!/bin/sh
# Mounts example/demo, checks passthrough, the prefix query, and the build.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
cp -r "$here/example/demo" "$work/proj"
mkdir "$work/mnt"
"$here/ccoup" "$work/proj" "$work/mnt"
trap 'fusermount3 -u "$work/mnt" 2>/dev/null || umount "$work/mnt"; rm -rf "$work"' EXIT
m=$work/mnt
fail() { echo "FAIL: $*"; exit 1; }

ls "$m" | grep -qx query || fail "query not listed at root"
ls "$m/query" | grep -qx prefix || fail "prefix not listed"
cmp "$m/src/managed/function_vec_push.c" "$work/proj/src/managed/function_vec_push.c" || fail passthrough

q=$m/query/prefix/vec_.c
grep -q '^// ccoup query: prefix vec_ (3 declarations)' "$q" || { cat "$q"; fail "vec_ count"; }
grep -q 'struct vec {' "$q" && fail "struct vec should not match vec_"
grep -q '(4 declarations)' "$m/query/prefix/vec.c" || fail "vec count"
grep -q 'struct vec {' "$m/query/prefix/vec.c" || fail "struct missing from vec"
grep -q 'static void vec_grow' "$q" || fail "static fn missing from vec_"
grep -q 'say_hello' "$q" && fail "say_hello leaked into vec_"
[ "$(stat -c %s "$q")" -eq "$(cat "$q" | wc -c)" ] || fail "size mismatch"
tail -n +2 "$m/query/prefix/VEC_.c" | cmp -s - "$(tail -n +2 "$q" > "$work/q"; echo "$work/q")" || fail "prefix not case-insensitive"
grep -q '(0 declarations)' "$m/query/prefix/nothing_.c" || fail "empty query"
grep -q '(9 declarations)' "$m/query/prefix/.c" 2>/dev/null && fail "'.c' should not be a query"
( echo x > "$q" ) 2>/dev/null && fail "query writable"

# Views: one marker per declaration, no include plumbing.
grep -qx '// ccoup function vec_push' "$q" || fail "function marker"
grep -qx '// ccoup global vec_pushes' "$q" || fail "global marker"
[ "$(grep -c '^// ccoup function vec_push$' "$q")" -eq 1 ] || fail "function shown twice"
[ "$(grep -c '^// ccoup global vec_pushes$' "$q")" -eq 1 ] || fail "global shown twice"
grep -q '^extern\|^void vec_push(.*;' "$q" && fail "forward declaration in view"
grep -q '(0 declarations)' "$m/query/prefix/say_hello.c" || fail "lone forward declaration in view"
grep -qx '// ccoup struct vec' "$m/query/prefix/vec.c" || fail "struct marker"
grep -q '#include\|#pragma once\|ccoup from:' "$m/query/prefix/vec.c" && fail "plumbing in view"
grep -qx '// ccoup' "$m/query/prefix/vec.c" && fail "empty ccoup line in view"
grep -q '#include' "$m/src/managed/function_vec_push.c" || fail "include missing from real file"

# Only real plumbing is hidden, not lookalikes in comments, strings or code.
cat > "$work/proj/src/managed/function_tricky.c" <<'END'
//ccoup

  #  include <stdio.h>
#pragma  once
/* Usage:
#include "kept_in_comment.h"
*/
#pragma pack(1)
// ccoup keep_directive
const char *tricky(void) { return "/*"; }
#include "hidden_after_string.h"
int last;
END
printf '// ccoup query: prefix tricky (1 declarations)\n
// ccoup function tricky
/* Usage:
#include "kept_in_comment.h"
*/
#pragma pack(1)
// ccoup keep_directive
const char *tricky(void) { return "/*"; }
int last;
' > "$work/want"
cmp "$work/want" "$m/query/prefix/tricky.c" || fail "tricky view"
: > "$work/proj/src/managed/function_tricky.c"
grep -qx '// ccoup function tricky' "$m/query/prefix/tricky.c" || fail "empty declaration file"
rm "$work/proj/src/managed/function_tricky.c"

# Edits through the mount reach the project and show up in queries.
printf '// ccoup\nint vec_extra;\n' > "$m/src/managed/global_vec_extra.c"
[ -f "$work/proj/src/managed/global_vec_extra.c" ] || fail "create passthrough"
grep -q 'int vec_extra' "$q" || fail "query not live"
rm "$m/src/managed/global_vec_extra.c"

make -s -C "$m" >/dev/null
"$m/demo" | grep -q 'len=10 pushes=10' || fail "demo output"
echo "all tests passed"
