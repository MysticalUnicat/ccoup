#!/bin/sh
# Checks /query/errors/<file>: the errors in a file of the project as it is on disk.
# The numbers are those of the acceptance criteria in proposals/query-errors/proposal.md.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
c=$here/ccoup p=$work/demo m=
clean_up() { # nothing may be left that blocks, or that rm could walk into
    chmod -R u+rw "$p/src" 2>/dev/null || :
    if [ -n "$m" ]; then
        fusermount3 -u "$m" 2>/dev/null || { pkill -KILL -f "^$c $work/"; fusermount3 -uz "$m" 2>/dev/null; } || :
    fi
    rm -rf --one-file-system "${work:?}"
}
trap clean_up EXIT
trap 'exit 1' HUP INT TERM
fail() {
    echo "FAIL: $*"
    [ ! -s "$work/err" ] || { echo "stderr:"; head -n 20 "$work/err"; }
    [ ! -s "$work/got" ] || { echo "got:"; head -n 20 "$work/got"; }
    exit 1
}
mount_it() { # mount_it [-D...]
    m=$work/mnt
    "$c" "$p" "$m" "$@" || fail "mount $*"
}
unmount() { fusermount3 -u "$m" || fail "unmount"; m=; }
get() { # get <file>: its errors, in got
    : > "$work/got"
    timeout 60 cat "$m/query/errors/$1" > "$work/got" 2> "$work/err" || fail "cannot read the errors of $1"
}
is() { # is <file> <text>: exactly those errors
    get "$1"
    if [ -n "$2" ]; then printf '%s\n' "$2"; fi | diff -u - "$work/got" || fail "errors of $1"
}
has() { # has <file> <regular expression>: a line that matches as a whole
    get "$1"
    grep -qx -- "$2" "$work/got" || fail "errors of $1: no line $2"
}
as_decls() { # as_decls <file> [-D...]: what ccoup decls prints, with paths relative to the project
    f=$1
    shift
    "$c" decls "$p" "$f" "$@" 2>&1 > /dev/null | sed "s,^$p/,," > "$work/want"
    [ -s "$work/want" ] || fail "the test needs errors in $f"
    get "$f"
    diff -u "$work/want" "$work/got" || fail "errors of $f are not those of ccoup decls $*"
}
absent() { # absent <path in /query>
    ls -d "$m/query/$1" > "$work/got" 2> "$work/err" && fail "$1 exists"
    grep -q 'No such file' "$work/err" || fail "$1: not told that it does not exist"
}

cp -r "$here/example/demo" "$p"; rm -f "${p:?}/demo"
mkdir "$work/mnt"
u=$p/src/unmanaged
long=$(printf '%0100d' 0 | tr 0 d) # a name of 100 bytes
deep=src/unmanaged/$long/$long/$long
mkdir -p "$u/sub/deep" "$u/bad" "$p/$deep" "$p/src/demo/below" "$p/other" "$u/.dot"
printf 'void syn(void) { int x = 1; }}\nint after(void) { return 0 }\nint last;\n' > "$u/syn.c"
for f in src/unmanaged/sub/deep/syn.c $deep/syn.c src/demo/below/syn.c src/demo/.dot.c src/unmanaged/.dot.c \
    src/unmanaged/.dot/syn.c src/unmanaged/syn.txt src/syn.c other/syn.c syn.c; do
    cp "$u/syn.c" "$p/$f"
done
printf 'int mix(void) { return nofun(; }\n' > "$u/mix.c"
printf 'int before;\n#include "nowhere.h"\nint miss(void);\n' > "$u/miss.c"
printf 'int before;\n\n#include <no_such_system.h>\n' > "$u/miss_system.c"
printf '#pragma once\nint ok_h;\nint bad_h = ;\n' > "$u/broken.h"
printf 'int first;\n#include "broken.h"\nint user;\n' > "$u/user.c"
printf '#include "../broken.h"\nint up;\n' > "$u/sub/up.c"
printf '#define FILE ;=\n#include <stdio.h>\n' > "$u/system.c"
printf 'int n;\n/* never closed\n' > "$u/comment.c"
printf 'int call(void)\n{\n    return nofun(1);\n}\n' > "$u/call.c"
printf 'int var(void)\n{\n    return novar;\n}\n' > "$u/var.c"
printf 'int *p = 3.0;\nint a(void)\n{\n    return novar;\n}\nint b(void) { return nofun(); }\n' > "$u/both.c"
printf 'int *p = 3.0;\n' > "$u/type.c"
printf 'static inline int lazy(void) { return nofun(1); }\n' > "$u/lazy.h"
printf '#include "lazy.h"\nint diligent(void) { return lazy(); }\n' > "$u/diligent.c"
printf '#ifndef NEED\nint need = ;\n#endif\n#ifdef HARM\n\nint harm = ;\n#endif\n' > "$u/need.c"
printf 'int level(void) { return LEVEL; }\n' > "$u/level.c"
printf '#include <stdio.h>\n#include "demo/function_vec_push.h"\nvoid good(struct vec *v) { vec_push(v, 1); puts(""); }\n' > "$u/good.c"
printf 'int notes = ;\n' > "$p/src/demo/notes.c"
ln -s syn.c "$u/link.c"
ln -s function_main.c "$p/src/demo/link.c"
mount_it

# 1. The messages of ccoup decls.
as_decls src/unmanaged/syn.c
[ "$(wc -l < "$work/got")" -gt 1 ] || fail "the test needs a file with several errors"
as_decls src/unmanaged/sub/deep/syn.c
grep -v '^src/unmanaged/sub/deep/syn\.c:[0-9][0-9]*:[0-9][0-9]*: .' "$work/got" && fail "not <path>:<line>:<column>: <message>"
as_decls src/unmanaged/mix.c # without the names that nothing declares
as_decls src/demo/notes.c # whatever the name
s=$(stat -c %s "$m/query/errors/src/unmanaged/syn.c") || fail "size of syn.c"
get src/unmanaged/syn.c
[ "$s" = "$(wc -c < "$work/got")" ] || fail "size of syn.c"
# A message without a place.
is src/unmanaged/comment.c 'src/unmanaged/comment.c: unfinished comment'

# 2. Headers that are not found.
has src/unmanaged/miss.c 'src/unmanaged/miss\.c:2:[0-9]*: .*nowhere\.h.*'
has src/unmanaged/miss_system.c 'src/unmanaged/miss_system\.c:3:[0-9]*: .*no_such_system\.h.*'

# 3. Errors in headers.
as_decls src/unmanaged/user.c
for f in user.c sub/up.c broken.h; do
    has src/unmanaged/$f 'src/unmanaged/broken\.h:3:[0-9]*: syntax error .*'
    grep -v '^src/unmanaged/broken\.h:3:' "$work/got" && fail "errors of $f: other places than the header"
done
get src/unmanaged/system.c
[ -s "$work/got" ] || fail "no errors in a system header"
grep -v '^<[^<>:]*\.h>:[0-9][0-9]*:[0-9][0-9]*: .' "$work/got" && fail "errors in a system header: not <header.h>"

# 5. Names that nothing declares, and types.
is src/unmanaged/call.c 'src/unmanaged/call.c:3: nothing declares nofun'
is src/unmanaged/var.c 'src/unmanaged/var.c:3: nothing declares novar'
get src/unmanaged/both.c
printf 'src/unmanaged/both.c:%s\n' '4: nothing declares novar' '6: nothing declares nofun' > "$work/want"
sort "$work/got" | diff -u "$work/want" - || fail "undeclared names next to a type error"
is src/unmanaged/type.c ''
is src/unmanaged/diligent.c '' # the name is in the header
is src/unmanaged/lazy.h 'src/unmanaged/lazy.h:1: nothing declares nofun'
is src/unmanaged/level.c 'src/unmanaged/level.c:1: nothing declares LEVEL'

# 6. Without errors. What is read is never old.
for f in src/unmanaged/good.c src/unmanaged/hello.c src/demo/function_main.c src/demo/function_vec_push.c \
    src/demo/function_vec_grow.h src/demo/global_vec_pushes.c include/demo/struct_vec.h include/demo/function_vec_push.h; do
    [ -f "$m/query/errors/$f" ] || fail "no errors file for $f"
    [ ! -s "$m/query/errors/$f" ] || fail "size of the errors of $f"
    is $f ''
done
for k in 1 2 3; do
    echo 'int good = ;' > "$u/good.c"
    has src/unmanaged/good.c 'src/unmanaged/good\.c:1:[0-9]*: syntax error .*'
    echo 'int good = 1;' > "$u/good.c"
    is src/unmanaged/good.c ''
done
printf '#pragma once\nint ok_h;\nint bad_h = 1;\n' > "$u/broken.h" # a header
is src/unmanaged/user.c ''
printf '#pragma once\nint ok_h;\nint bad_h = ;\n' > "$u/broken.h"
has src/unmanaged/user.c 'src/unmanaged/broken\.h:3:[0-9]*: syntax error .*'
printf 'int nowhere;\n' > "$u/nowhere.h" # one that was missing
is src/unmanaged/miss.c ''
rm "${u:?}/nowhere.h"
has src/unmanaged/miss.c 'src/unmanaged/miss\.c:2:[0-9]*: .*nowhere\.h.*'
echo 'int late = ;' > "$u/late.c" # a new file, and one that is gone
has src/unmanaged/late.c 'src/unmanaged/late\.c:1:[0-9]*: syntax error .*'
rm "${u:?}/late.c"
absent errors/src/unmanaged/late.c

# 4. Managed files that are changed themselves, directly or in the mount.
f=src/demo/function_vec_push.c
cp "$p/$f" "$work/push.c"
line=$(grep -n 'vec_pushes++;' "$p/$f" | cut -d: -f1)
[ "$line" -gt 5 ] || fail "the test needs a line that is not the same as in a view"
for d in "$p" "$m"; do
    sed 's/vec_pushes++;/vec_pushes += ;/' "$work/push.c" > "$d/$f"
    has $f "$f:$line:[0-9]*: syntax error on ; .*"
    as_decls $f
    cp "$work/got" "$work/push"
    unmount; mount_it
    get $f
    diff -u "$work/push" "$work/got" || fail "errors of a managed file after mounting again"
    cat "$work/push.c" > "$p/$f"
    is $f ''
done
grep -v '^#include "function_vec_grow.h"$' "$work/push.c" > "$p/$f" # an #include that saving would add
line=$(grep -n 'vec_grow(v);' "$p/$f" | cut -d: -f1)
is $f "$f:$line: nothing declares vec_grow"
cat "$work/push.c" > "$p/$f"
h=include/demo/struct_vec.h
cp "$p/$h" "$work/vec.h"
echo 'int broken = ;' >> "$p/$h"
line=$(grep -n '^int broken' "$p/$h" | cut -d: -f1)
for g in $h $f; do has $g "$h:$line:[0-9]*: syntax error .*"; done # 3
cat "$work/vec.h" > "$p/$h"
is $f ''

# 8. Files that views call unparsed. Each has zzz, so one view has them all.
bad() { printf "int zzz_$1;\n$2" > "$u/bad/$1.c"; }
bad brace 'int f(void) {\n'
bad comment '/* never closed\n'
bad string 'char *s = "abc;\n'
bad number 'int x = 08;\n'
bad char '@\n'
bad bytes '\001\377\n'
bad nul 'int x = \000;\n'
bad header '#include "nowhere.h"\n'
bad directory '#include "sub"\n'
bad include '#include\n'
bad in_header '#include "../broken.h"\n'
bad error '#error no\n'
bad if '#if 1\n'
bad endif '#endif\n'
bad expression '#if 1 /\n#endif\n'
bad macro '#define F(x) x\nint x = F(1;\n'
bad itself '#include "itself.c"\n'
timeout 60 cat "$m/query/prefix/zzz.c" > "$work/view" || fail "read a view"
sed -n 's,^// ccoup unparsed ,,p' "$work/view" > "$work/unparsed"
for f in brace comment string header in_header error if; do
    grep -qx "bad/$f.c" "$work/unparsed" || fail "the test needs bad/$f.c to be unparsed"
done
while read -r f; do
    get "src/unmanaged/$f"
    [ -s "$work/got" ] || fail "$f is unparsed, but has no errors"
    grep -av '^\(src/unmanaged/[^:]*\|<[^<>:]*>\):.' "$work/got" && fail "errors of $f: a line without a path"
done < "$work/unparsed"

# 9. What does not exist.
for f in src/unmanaged/none.c src/demo/function_none.c include/demo/none.h src/demo.c src/unmanaged.c src.c \
    src/unmanaged/sub.c src/unmanaged/sub/deep.c src/none/x.c Makefile src/unmanaged/syn.txt src/unmanaged/syn \
    src/unmanaged/link.c src/demo/link.c src/unmanaged/.dot.c src/demo/.dot.c src/unmanaged/.dot/syn.c \
    src/demo/below/syn.c src/syn.c other/syn.c syn.c none none.c; do
    absent "errors/$f"
done
mkdir "$u/dir.c"
[ ! -f "$m/query/errors/src/unmanaged/dir.c" ] || fail "a directory has an errors file"
rmdir "$u/dir.c"

# 9. They can only be read.
snap() { # snap <file>: every file of the project, with its time and text, but the cache
    (cd "$p" && find . -xdev ! -name '.ccoup-cache.db*' ! -path . -printf '%y %m %p %s %T@\n' | sort &&
        find . -xdev -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort) > "$1"
}
e=$m/query/errors/src/unmanaged
snap "$work/before"
[ "$(stat -c %A "$e/syn.c")" = -r--r--r-- ] || fail "syn.c is not read-only"
for f in syn.c hello.c; do
    ( echo x > "$e/$f" ) 2> /dev/null && fail "$f can be written"
    ( echo x >> "$e/$f" ) 2> /dev/null && fail "$f can be appended to"
    ( : <> "$e/$f" ) 2> /dev/null && fail "$f can be opened for reading and writing"
    rm "${e:?}/${f:?}" 2> /dev/null < /dev/null && fail "$f can be deleted"
done
( : > "$e/made.c" ) 2> /dev/null && fail "an errors file can be made"
mkdir "$e/made" 2> /dev/null && fail "a directory can be made"
snap "$work/after"
diff -u "$work/before" "$work/after" || fail "trying to write changed the project"
as_decls src/unmanaged/syn.c

# 10. Where it is listed. The whole list of /query is checked in the tests of views.
ls "$m/query" | grep -qx errors || fail "errors is not listed"
for d in users=full targets=signature users=signature/uses=marker; do
    ls "$m/query/$d" > "$work/got" || fail "ls $d"
    grep -qx errors "$work/got" && fail "errors is listed in $d"
    absent "$d/errors"
    absent "$d/errors/src/unmanaged/syn.c"
done

# 11. Directories, which list nothing.
for d in '' /src /include /src/demo /include/demo /src/unmanaged /src/unmanaged/sub /src/unmanaged/sub/deep; do
    [ -d "$m/query/errors$d" ] || fail "errors$d is not a directory"
    ls -A "$m/query/errors$d" > "$work/got" 2> "$work/err" || fail "ls errors$d"
    [ ! -s "$work/got" ] || fail "ls errors$d gives something"
done
for d in other src/none; do absent errors/$d; done

# 12. Long paths, but only for these.
[ ${#deep} -gt 255 ] || fail "the test needs a longer path"
as_decls $deep/syn.c
[ -d "$m/query/errors/$deep" ] || fail "a directory with a long path"
absent errors/$deep/none.c
name=$(printf '%0248d' 0 | tr 0 n)
ls -d "$m/query/prefix/$name.c" > /dev/null || fail "the longest view"
for n in ${name}n ${name}nnnnn; do absent "prefix/$n.c"; done

# 13. Reading changes nothing. There is a save and a refused one, which stay as they are.
made() { # made <file>: what is in /query/failed, /query/saved and /query/checked
    for f in $(cd "$m/query" && find failed saved checked | sort); do
        echo "== $f"
        [ -d "$m/query/$f" ] || sed '1s/view [0-9a-f]*:/view:/' "$m/query/$f" # current.c has a new id every time
    done > "$1"
}
cat "$m/query/prefix/vec_push.c" > "$work/v.c"
sed 's/vec_pushes++/vec_pushes += 1/' "$work/v.c" > "$m/query/prefix/vec_push.c" || fail "save"
cat "$m/query/prefix/vec_push.c" > "$work/v.c" # a view that is out of date when it is saved
sed 's/vec_pushes += 1/vec_pushes += 2/' "$work/v.c" > "$work/v2.c"
sed 's/vec_pushes += 1/vec_pushes += 3/' "$p/src/demo/function_vec_push.c" > "$work/push3.c"
cat "$work/push3.c" > "$p/src/demo/function_vec_push.c"
( cat "$work/v2.c" > "$m/query/prefix/vec_push.c" ) 2> /dev/null && fail "the test needs a save that is refused"
[ -n "$(ls "$m/query/saved")" ] && [ -n "$(ls "$m/query/failed")" ] || fail "the test needs both kinds of save"
snap "$work/before"; made "$work/made"
for f in src/unmanaged/syn.c src/unmanaged/call.c src/unmanaged/good.c src/unmanaged/broken.h src/unmanaged/miss.c \
    src/demo/function_vec_push.c src/demo/notes.c include/demo/struct_vec.h; do
    get $f
done
snap "$work/after"; diff -u "$work/before" "$work/after" || fail "reading errors changed the project"
made "$work/after"; diff -u "$work/made" "$work/after" || fail "reading errors changed failed or saved"

# 14. A file that cannot be read.
if [ "$(id -u)" -ne 0 ]; then
    chmod a-r "$u/syn.c"
    timeout 60 cat "$m/query/errors/src/unmanaged/syn.c" > "$work/got" 2> "$work/err" && fail "no error for a file that cannot be read"
    grep -q 'Permission denied' "$work/err" || fail "another error than that of the file"
    chmod u+r "$u/syn.c"
    as_decls src/unmanaged/syn.c
fi

# Several at once.
get src/unmanaged/syn.c; cp "$work/got" "$work/want"
for k in 1 2 3 4 5 6; do timeout 60 cat "$m/query/errors/src/unmanaged/syn.c" > "$work/par$k" 2>&1 & done; wait
for k in 1 2 3 4 5 6; do cmp "$work/want" "$work/par$k" || fail "at once"; done

# A file that includes its own errors must not wait for itself.
echo "#include \"$m/query/errors/src/unmanaged/own.c\"" > "$u/own.c"
has src/unmanaged/own.c 'src/unmanaged/own\.c:1:[0-9]*: .*own\.c.*'
rm "${u:?}/own.c"

# 7 and 1. The -D options of the mount.
has src/unmanaged/need.c 'src/unmanaged/need\.c:2:[0-9]*: syntax error .*'
as_decls src/unmanaged/need.c
unmount; mount_it -DNEED -DLEVEL=3
is src/unmanaged/need.c ''
is src/unmanaged/level.c ''
unmount; mount_it -DNEED -DHARM
as_decls src/unmanaged/need.c -DNEED -DHARM
has src/unmanaged/need.c 'src/unmanaged/need\.c:6:[0-9]*: syntax error .*'
unmount; mount_it -DLEVEL=3 -DLEVEL=4 # MIR has a warning about that for every file, which is no error
"$c" decls "$p" src/unmanaged/hello.c -DLEVEL=3 -DLEVEL=4 2>&1 > /dev/null | grep -q LEVEL || fail "the test needs a warning"
is src/unmanaged/hello.c ''
is src/unmanaged/call.c 'src/unmanaged/call.c:3: nothing declares nofun'
unmount

# Mounted over itself, which hides the files.
"$c" decls "$p" src/unmanaged/user.c 2>&1 > /dev/null | sed "s,^$p/,," > "$work/want"
m=$p
"$c" "$p" "$m" || fail "mount over itself"
get src/unmanaged/user.c
diff -u "$work/want" "$work/got" || fail "mounted over itself"
is src/unmanaged/call.c 'src/unmanaged/call.c:3: nothing declares nofun'
unmount
echo "errors: all tests passed"
