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
cmp "$m/src/demo/function_vec_push.c" "$work/proj/src/demo/function_vec_push.c" || fail passthrough

q=$m/query/prefix/vec_.c
grep -Eq '^// ccoup view [0-9a-f]{8}: prefix vec_ \(3 declarations\)' "$q" || { cat "$q"; fail "vec_ count"; }
grep -q 'struct vec {' "$q" && fail "struct vec should not match vec_"
grep -q '(4 declarations)' "$m/query/prefix/vec.c" || fail "vec count"
grep -q 'struct vec {' "$m/query/prefix/vec.c" || fail "struct missing from vec"
grep -q 'static void vec_grow' "$q" || fail "static fn missing from vec_"
grep -q 'say_hello' "$q" && fail "say_hello leaked into vec_"
[ "$(stat -c %s "$q")" -eq "$(cat "$q" | wc -c)" ] || fail "size mismatch"
tail -n +2 "$m/query/prefix/VEC_.c" | cmp -s - "$(tail -n +2 "$q" > "$work/q"; echo "$work/q")" || fail "prefix not case-insensitive"
grep -q '(0 declarations)' "$m/query/prefix/nothing_.c" || fail "empty query"
grep -q '(9 declarations)' "$m/query/prefix/.c" 2>/dev/null && fail "'.c' should not be a query"
[ "$(head -n 1 "$q")" != "$(head -n 1 "$q")" ] || fail "two views have the same id"

# Views: one marker per declaration, no include plumbing.
grep -qx '// ccoup demo function vec_push' "$q" || fail "function marker"
grep -qx '// ccoup demo global vec_pushes' "$q" || fail "global marker"
[ "$(grep -c '^// ccoup demo function vec_push$' "$q")" -eq 1 ] || fail "function shown twice"
[ "$(grep -c '^// ccoup demo global vec_pushes$' "$q")" -eq 1 ] || fail "global shown twice"
grep -q '^extern\|^void vec_push(.*;' "$q" && fail "forward declaration in view"

# Unmanaged definitions are found by parsing.
view() { # view <prefix> <expected output>
    sed '1s/view [0-9a-f]*:/query:/' "$m/query/prefix/$1.c" > "$work/got"
    printf '%s\n' "$2" | diff -u - "$work/got" || fail "view $1"
}
view say_hello '// ccoup query: prefix say_hello (1 declarations)

// ccoup unmanaged function hello.c:3-hello.c:3
void say_hello(void) { puts("hello from unmanaged"); }'
um=$work/proj/src/unmanaged
mkdir -p "$um/sub"
cat > "$um/sub/zed.c" <<'END'
#include "demo/struct_vec.h"
extern int zed_fwd;
/* not part of the range */
static int
zed_fn(struct vec *v)
{
    return (int)v->len;
}
int zed_a, zed_b;
int other, zed_c = 1;
#include "../end.h"
int zed_macro(void) { END_MACRO
END
printf '#define END_MACRO \\\n  return 0; \\\n  }\n' > "$um/end.h"
printf 'struct zed { int x; };' > "$um/a.h"
view zed '// ccoup query: prefix zed (5 declarations)

// ccoup unmanaged struct a.h:1-a.h:1
struct zed { int x; };

// ccoup unmanaged function sub/zed.c:4-sub/zed.c:8
static int
zed_fn(struct vec *v)
{
    return (int)v->len;
}

// ccoup unmanaged global sub/zed.c:9-sub/zed.c:9
int zed_a, zed_b;

// ccoup unmanaged global sub/zed.c:10-sub/zed.c:10
int other, zed_c = 1;

// ccoup unmanaged function sub/zed.c:12-sub/zed.c:12
int zed_macro(void) { END_MACRO'
printf 'int bad_before;\nint bad bad;\nint bad_after;\n' > "$um/bad.c"
view bad '// ccoup query: prefix bad (0 declarations)

// ccoup unparsed bad.c'
sed -i 's/bad bad/bad_now/' "$um/bad.c" # and back when it is repaired
view bad '// ccoup query: prefix bad (3 declarations)

// ccoup unmanaged global bad.c:1-bad.c:1
int bad_before;

// ccoup unmanaged global bad.c:2-bad.c:2
int bad_now;

// ccoup unmanaged global bad.c:3-bad.c:3
int bad_after;'
grep -q 'unparsed' "$m/query/prefix/zed.c" && fail "unrelated unparsed file in view"
pids=
for i in 1 2 3 4 5 6 7 8; do
    (for j in 1 2 3 4 5; do cat "$m/query/prefix/zed.c"; done | grep -c '^// ccoup unmanaged' | grep -qx 25) &
    pids="$pids $!"
done
for p in $pids; do wait "$p" || fail "concurrent reads"; done

# Results are cached, but follow changes to a file and to its headers.
printf '#include "h.h"\nint T1(void) { return 0; }\n' > "$um/cached.c"
printf '#define T1 cache_one\n' > "$um/h.h"
sleep 0.2
for name in cache_one cache_two cache_six; do
    printf "#define T1 $name\n" > "$um/h.h"
    grep -q '(1 declarations)' "$m/query/prefix/$name.c" || fail "stale header ($name)"
    sleep 0.2
    grep -q '(1 declarations)' "$m/query/prefix/$name.c" || fail "lost $name"
done
printf '\nint cache_new;\n' > "$um/cached.c"
grep -q 'cached.c:2-cached.c:2' "$m/query/prefix/cache_new.c" || fail "stale file"
grep -q '(0 declarations)' "$m/query/prefix/cache_six.c" || fail "stale declaration"
printf '#include "late.h"\nint cache_late;\n' > "$um/cached.c"
grep -q 'unparsed cached.c' "$m/query/prefix/cache_late.c" || fail "missing header not reported"
: > "$um/late.h"
sleep 2.2
grep -q 'unparsed cached.c' "$m/query/prefix/cache_late.c" && fail "late header not noticed"
rm "$um/cached.c" "$um/h.h" "$um/late.h"
rm "$um/bad.c" "$um/a.h" "$um/end.h" "$um/sub/zed.c"
rmdir "$um/sub"
grep -qx '// ccoup demo struct vec' "$m/query/prefix/vec.c" || fail "struct marker"
grep -q '#include\|#pragma once\|ccoup from:' "$m/query/prefix/vec.c" && fail "plumbing in view"
grep -qx '// ccoup' "$m/query/prefix/vec.c" && fail "empty ccoup line in view"
grep -q '#include' "$m/src/demo/function_vec_push.c" || fail "include missing from real file"

# Only real plumbing is hidden, not lookalikes in comments, strings or code.
cat > "$work/proj/src/demo/function_tricky.c" <<'END'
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
// ccoup demo function tricky
/* Usage:
#include "kept_in_comment.h"
*/
#pragma pack(1)
// ccoup keep_directive
const char *tricky(void) { return "/*"; }
int last;
' > "$work/want"
sed '1s/view [0-9a-f]*:/query:/' "$m/query/prefix/tricky.c" | cmp "$work/want" - || fail "tricky view"
: > "$work/proj/src/demo/function_tricky.c"
grep -qx '// ccoup demo function tricky' "$m/query/prefix/tricky.c" || fail "empty declaration file"
rm "$work/proj/src/demo/function_tricky.c"

# Edits through the mount reach the project and show up in queries.
printf '// ccoup\nint vec_extra;\n' > "$m/src/demo/global_vec_extra.c"
[ -f "$work/proj/src/demo/global_vec_extra.c" ] || fail "create passthrough"
grep -q 'int vec_extra' "$q" || fail "query not live"
rm "$m/src/demo/global_vec_extra.c"

make -s -C "$m" >/dev/null
"$m/demo" | grep -q 'len=10 pushes=10' || fail "demo output"
echo "all tests passed"
