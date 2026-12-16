#!/bin/sh
# Checks a project with more than one module: two programs and two libraries.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
p=$work/soup m=$work/mnt
trap 'fusermount3 -u "$m" 2>/dev/null || :; rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; cat "$m"/query/failed/*/reason 2>/dev/null; exit 1; }
markers() { sed -n '2,$ s/^\/\/ ccoup //p' "$m/$1.c"; }
check() { markers "$1" > "$work/got"; printf '%s\n' "$2" | diff -u - "$work/got" || fail "$1"; }
save() { cat "$work/v.c" > "$m/$1.c" || fail "save $1"; }
refuse() { # refuse <view> <text of the reason>
    before=$(find "$p/src" "$p/include" -type f -exec cksum {} + | sort)
    ( cat "$work/v.c" > "$m/$1.c" ) 2>/dev/null && fail "saved although: $2"
    [ "$before" = "$(find "$p/src" "$p/include" -type f -exec cksum {} + | sort)" ] || fail "files changed: $2"
    i=$(sed -n '1s/.*view \([0-9a-f]*\):.*/\1/p' "$work/v.c")
    grep -qF -- "$2" "$m/query/failed/$i/reason" || fail "wrong reason, not: $2"
}
build() {
    make -s -C "$p" CFLAGS='-Wall -Werror' > "$work/cc" 2>&1 || fail "build: $(cat "$work/cc")"
}

"$here/ccoup" new "$p" "$m" || fail new
mkdir "$m/src/tool" "$m/src/lib_1" "$m/src/lib_2"
[ "$(ls "$m/src" | tr '\n' ' ')" = 'lib_1 lib_1.c lib_2 lib_2.c soup soup.c tool tool.c unmanaged ' ] ||
    fail "ls src: $(ls "$m/src")"

mkdir "$p/src/not one"; [ -e "$m/src/not one.c" ] && fail "a module with a space"
rmdir "$p/src/not one"

# A library is filled through its own view, where its name can be left out.
cat "$m/src/lib_1.c" > "$work/v.c"
cat >> "$work/v.c" <<'X'
// ccoup struct pt
struct pt { int x; };
// ccoup function helper
static int helper(int x) { return x + 1; }
// ccoup function one
int one(struct pt *p) { return helper(p->x); }
X
save src/lib_1
check src/lib_1 'lib_1 struct pt
lib_1 function helper
lib_1 function one'
[ -f "$p/include/lib_1/struct_pt.h" ] && [ -f "$p/src/lib_1/function_helper.h" ] || fail files

# Elsewhere it has to be said, unless the view has only one such declaration.
cat "$m/src.c" > "$work/v.c"; echo '// ccoup function two
int two(void) { return 2; }' >> "$work/v.c"
refuse src '"// ccoup function two" does not say which module'
cat "$m/src.c" > "$work/v.c"; echo '// ccoup lib_9 function two
int two(void) { return 2; }' >> "$work/v.c"
refuse src 'there is no module lib_9'

# The same static function and main again, in other modules.
cat "$m/src.c" > "$work/v.c"
cat >> "$work/v.c" <<'X'
// ccoup lib_2 function helper
static int helper(int x) { return x * 100; }
// ccoup lib_2 function two
int two(void) { struct pt p = {1}; return helper(one(&p)); }
// ccoup tool function main
int main(void) { return printf("tool %d\n", two()) < 0; }
X
sed -i '/ soup function main/,/^}/ s/return 0;/return printf("soup %d\\n", two() + 1) < 0;/' "$work/v.c"
save src
check src 'lib_1 struct pt
lib_1 function helper
lib_1 function one
lib_2 function helper
lib_2 function two
soup function main
tool function main'
head -n 5 "$p/src/lib_2/function_two.c" > "$work/got"
printf '#include "%s"\n' lib_2/function_two.h lib_1/function_one.h lib_1/struct_pt.h function_helper.h |
    sed '1i // ccoup' | diff - "$work/got" || fail "includes of two"
build
[ "$("$p/soup") $("$p/tool")" = 'soup 201 tool 200' ] || fail "output"

# Queries keep the two helpers apart.
check query/with_dep/two 'lib_1 struct pt
lib_1 function one
lib_2 function helper
lib_2 function two'
check query/with_dep/one 'lib_1 struct pt
lib_1 function helper
lib_1 function one'
check query/depends_on/helper 'lib_1 function helper
lib_1 function one
lib_2 function helper
lib_2 function two'
cat "$m/query/prefix/helper.c" > "$work/v.c"
sed -i 's/ccoup lib_. function/ccoup function/' "$work/v.c"
refuse query/prefix/helper 'does not say which module'

# Changing the module in a marker moves the declaration.
cat "$m/query/prefix/one.c" > "$work/v.c"
sed -i 's/ccoup lib_1 /ccoup lib_2 /' "$work/v.c"; save query/prefix/one
save query/prefix/one
[ -f "$p/src/lib_2/function_one.c" ] && [ -f "$p/include/lib_2/function_one.h" ] || fail "not moved"
[ -e "$p/src/lib_1/function_one.c" ] || [ -e "$p/include/lib_1/function_one.h" ] && fail "still there"
grep -q '"lib_2/function_one.h"' "$p/src/lib_2/function_two.c" || fail "include of moved"
build
[ "$("$p/tool")" = 'tool 10000' ] || fail "the other helper is not used: $("$p/tool")"
cat "$m/src/lib_2.c" > "$work/v.c"
sed -i 's/ccoup lib_2 function helper/ccoup lib_1 function helper/' "$work/v.c"
refuse src/lib_2 'function helper already exists in lib_1'

# A static function is not for other modules.
cat "$m/src/tool.c" > "$work/v.c"; sed -i 's/two()/two() + helper(1)/' "$work/v.c"; save src/tool
grep -q 'ccoup error .*helper' "$m/src/tool.c" || fail "helper is known in tool"
sed -i 's/ + helper(1)//' "$work/v.c"; save src/tool

# A file that is open while a view takes its place still gets what is written.
python3 - "$m" "$p" <<'X' || fail "a file that turns into a view"
import os, sys
os.chdir(sys.argv[1] + '/src')
f = open('late.c', 'w'); f.write('int a;\n'); f.flush()
os.mkdir('late'); f.write('int b;\n'); f.flush(); os.fsync(f.fileno()); f.close()
assert open(sys.argv[2] + '/src/late.c').read() == 'int a;\nint b;\n'
assert open('late.c').read().startswith('// ccoup view')
X
rmdir "$m/src/late"; rm "$m/src/late.c"

# Promoting needs to know where to.
echo 'int three(void) { return 3; }' > "$p/src/unmanaged/three.c"
"$here/ccoup" promote "$p" function three 2> "$work/err" && fail "promoted to a guess"
grep -q 'say which module' "$work/err" || fail "message: $(cat "$work/err")"
"$here/ccoup" promote "$p" function three lib_9 2> "$work/err" && fail "promoted to nowhere"
grep -q 'no module lib_9' "$work/err" || fail "message: $(cat "$work/err")"
"$here/ccoup" promote "$p" function three lib_1 > /dev/null || fail promote
[ -f "$p/src/lib_1/function_three.c" ] && [ -f "$p/include/lib_1/function_three.h" ] || fail "promoted elsewhere"
build
echo "modules: all tests passed"
