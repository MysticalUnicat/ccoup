#!/bin/sh
# Checks `ccoup new`.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
m=$work/mnt
trap 'fusermount3 -u "$m" 2>/dev/null || :; fusermount3 -u "$work/over" 2>/dev/null || :; rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
ccoup=$here/ccoup
cd "$work"

# A new project is mounted, builds, and can be filled through a view.
"$ccoup" new soup mnt || fail "new"
[ "$(ls "$m" | tr '\n' ' ')" = 'Makefile include query src src.c ' ] || fail "files"
[ -d soup/include/soup ] && [ -d soup/src/soup ] && [ -d soup/src/unmanaged ] || fail "directories"
make -s -C "$m" >/dev/null 2>&1 && "$m/soup" || fail "build"
cat mnt/src/soup.c > v.c
sed -i 's/return 0;/return hello();/' v.c
printf '\n// ccoup soup function hello\nint hello(void) { return puts("hi") < 0; }\n' >> v.c
cat v.c > mnt/src/soup.c || fail "save"
grep -q 'ccoup error' mnt/src/soup.c && fail "errors"
[ -f soup/include/soup/function_hello.h ] || fail "header"
make -s -C "$m" >/dev/null && [ "$(mnt/soup)" = hi ] || fail "build after a change"
fusermount3 -u "$m"

# Nothing that exists is touched.
before=$(find soup -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort)
"$ccoup" new soup mnt 2> err && fail "project made twice"
grep -q 'soup: Directory not empty' err || fail "message: $(cat err)"
[ "$before" = "$(find soup -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort)" ] || fail "project changed"
mkdir hidden && touch hidden/.git
"$ccoup" new hidden mnt 2>/dev/null && fail "directory with a hidden file"
"$ccoup" new err mnt 2>/dev/null && fail "file as a project"
for name in 'a b' src query unmanaged '$x' .dot; do
    "$ccoup" new "$name" mnt 2> err && fail "project called $name"
    grep -q 'cannot be the name' err || fail "message for $name: $(cat err)"
    [ ! -e "$name" ] || fail "$name was left behind"
done
"$ccoup" new only 2>/dev/null && fail "no mountpoint"
[ ! -e only ] || fail "made in spite of wrong usage"

# An empty directory will do, and it can be mounted over itself, with options.
mkdir over
"$ccoup" new over over -DX -o fsname=soup || fail "over itself"
[ -f over/src/over.c ] || fail "mounted over itself"
grep -q '^soup .*/over ' /proc/mounts || fail "options"
fusermount3 -u over
echo "new: all tests passed"
