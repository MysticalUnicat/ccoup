#!/bin/sh
# Checks `ccoup query` and the cache that it shares with mounts.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
p=$work/demo m=$work/mnt c=$here/ccoup
cp -r "$here/example/demo" "$p"; mkdir "$m"
trap 'fusermount3 -u "$m" 2>/dev/null || :; rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; cat "$work/err" 2>/dev/null; exit 1; }
q() { "$c" query "$p" "$@" > "$work/out" 2> "$work/err" || fail "query $*"; }
body() { tail -n +2 "$1"; }
db() { python3 -I -c 'import sqlite3, sys
print(*[x for r in sqlite3.connect(sys.argv[1]).execute(sys.argv[2]) for x in r])' "$p/.ccoup-cache.db" "$1"; }
set_db() { python3 -I -c 'import sqlite3, sys
c = sqlite3.connect(sys.argv[1]); c.execute(sys.argv[2]); c.commit()' "$p/.ccoup-cache.db" "$1"; }

cat > "$p/src/unmanaged/lib.c" <<'X'
#include <stdio.h>
#include "demo/struct_vec.h"
#include "demo/function_vec_push.h"
#ifdef EXTRA
void extra(struct vec *v) { vec_push(v, 1); }
#endif
static void two(void) { puts("2"); }
static void one(struct vec *v) { vec_push(v, 1); two(); }
X
echo '#include "later.h"
void late(void) { two(); }' > "$p/src/unmanaged/late.c"

# Without a mount, with and without a cache, and with one that cannot be made.
for i in 1 2; do
    for a in 'depends_on vec_push' 'with_dep vec_push' 'related_to two' 'prefix vec' 'module demo' src; do
        q $a
        head -n 1 "$work/out" | grep -Eq '^// ccoup view [0-9a-f]{8}: .*\), not mounted [0-9a-f]{8}$' || fail "first line of $a"
        head -n 1 "$work/out" | grep -q 'view 00000000' && fail "no id for $a"
        n=$(echo "$a" | tr ' ' _)
        if [ $i = 1 ]; then mv "$work/out" "$work/$n"; else cmp "$work/out" "$work/$n" || fail "$a from the cache"; fi
    done
done
grep -q 'function_vec_push' "$work/depends_on_vec_push" && fail "file names in a view"
grep -q 'unmanaged function lib.c:8-lib.c:8' "$work/depends_on_vec_push" || fail "unmanaged user"
grep -q 'unparsed late.c' "$work/related_to_two" || fail "unparsed file"
chmod a-w "$p"; mv "$p/.ccoup-cache.db" "$work/db" 2>/dev/null || { chmod u+w "$p"; mv "$p/.ccoup-cache.db" "$work/db"; chmod a-w "$p"; }
q depends_on vec_push; cmp "$work/out" "$work/depends_on_vec_push" || fail "read-only project"
chmod u+w "$p"; mv "$work/db" "$p/.ccoup-cache.db"

# The cache is what is used: a name that only it has is shown.
set_db "update decl set name = 'cached' where name = 'two'"
q prefix cached; grep -q 'static void two' "$work/out" || fail "the cache is not used"

# But not for files that have changed since, or that are found at last.
echo 'int added;' >> "$p/src/unmanaged/lib.c"
q prefix cached; grep -q '(0 decl' "$work/out" || fail "old entry used"
q prefix added; grep -q 'int added' "$work/out" || fail "change not seen"
echo 'static void two(void);' > "$p/src/unmanaged/later.h"
q depends_on two; grep -q 'unmanaged function late.c' "$work/out" || fail "header that was missing"
sed -i 's/vec_push(v, 1); two()/two()/' "$p/src/unmanaged/lib.c"
q depends_on vec_push; grep -q 'lib.c' "$work/out" && fail "old use"

# -D options: the ones it was made with, unless others are given.
q prefix extra -DEXTRA; grep -q 'void extra' "$work/out" || fail "-D"
q prefix extra; grep -q 'void extra' "$work/out" || fail "-D not remembered"
[ "$("$c" promote "$p" -DOTHER 2>/dev/null | grep -c ' extra ')" = 0 ] || fail "promote with the wrong options"
[ "$(db "select value from meta where key = 'defines'")" = 'EXTRA
' ] || [ "$(db "select value from meta where key = 'defines'" | head -n 1)" = EXTRA ] || fail "promote changed the options"
q prefix extra -DNONE; grep -q 'void extra' "$work/out" && fail "old -D used"

# Damaged, or from another version: it is made again.
echo 'this is not a database, but it is a file that is long enough to look at' > "$p/.ccoup-cache.db"
q prefix vec; [ "$(db 'select count(*) > 0 from decl')" = 1 ] || fail "damaged cache"
set_db "update meta set value = 'old' where key = 'version'"
set_db "update decl set name = 'cached' where name = 'two'"
q prefix cached; grep -q '(0 decl' "$work/out" || fail "cache of another version used"

# Mounting makes it again, for everything, and keeps it to itself.
set_db "update decl set name = 'cached' where name = 'two'"
"$c" "$p" "$m" -DEXTRA
q depends_on vec_push
cat "$m/query/depends_on/vec_push.c" > "$work/view"
body "$work/view" | diff - "$work/out" > /dev/null && fail "first line missing"
body "$work/out" > "$work/a"; body "$work/view" | cmp - "$work/a" || fail "differs from the mount"
grep -q 'void extra' "$work/out" || fail "options of the mount"
head -n 1 "$work/out" | grep -q 'not mounted' && fail "mount not found"
ls -A "$m" | grep -q ccoup-cache && fail "cache is listed"
[ -e "$m/.ccoup-cache.db" ] && fail "cache can be seen"
[ "$(ls -A "$m/query" | tr '\n' ' ')" = 'check checked depends_on errors failed module prefix related_to saved src.c with_dep ' ] || fail "ls query"

# What it printed can be saved, and it finds the mount from any path.
sed 's/vec_pushes++/vec_pushes += 1/' "$work/out" > "$m/query/depends_on/vec_push.c" || fail "save"
grep -q 'vec_pushes += 1' "$p/src/demo/function_vec_push.c" || fail "not saved"
ln -s demo "$work/link"
for d in "$work/link" "$p/src/.." "$m"; do
    "$c" query "$d" prefix vec | head -n 1 | grep -q 'not mounted' && fail "mount of $d"
done
"$c" promote "$p" > /dev/null 2>&1 || fail "promote next to a mount"

# After that it has all files, and what was saved.
sleep 2
fusermount3 -u "$m"
while pgrep -f "$c $p $m" > /dev/null; do sleep 0.1; done
[ ! -e "$p/.ccoup-cache.db-journal" ] || fail "journal left"
[ "$(db "select count(*) from file where kind = 'uses'")" -ge 8 ] || fail "not filled: $(db "select path from file where kind = 'uses'")"
[ "$(db "select count(*) from decl where name = 'cached'")" = 0 ] || fail "not made again"
q depends_on vec_push; grep -q 'vec_pushes += 1' "$work/out" || fail "after unmounting"

# Mounted over itself.
"$c" "$p" "$p"
"$c" query "$p" prefix vec > "$work/out" || fail "over itself"
head -n 1 "$work/out" | grep -q 'not mounted' && fail "not found over itself"
fusermount3 -u "$p"

# Several at once.
for i in 1 2 3 4 5 6; do "$c" query "$p" depends_on vec_push -DEXTRA > "$work/par$i" & done; wait
for i in 2 3 4 5 6; do cmp "$work/par1" "$work/par$i" || fail "at once"; done
for a in 'nope x' 'module nope' 'depends_on' ''; do
    "$c" query "$p" $a > /dev/null 2>&1 && fail "query $a"
done
echo "cache: all tests passed"
