#!/bin/sh
# Checks `ccoup save`, without a mount and with one, and the ids of views that were
# printed without a mount.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
c=$here/ccoup base=$work/base
m= n=0 mode=none status=0
given= # the path that is given to "save", if it is not $p
export TMPDIR="$work/tmp"
mkdir "$TMPDIR"
clean_up() { # nothing may be left that blocks, or that rm could walk into
    if [ -n "$m" ]; then
        fusermount3 -u "$m" 2>/dev/null || { pkill -KILL -f "^$c $work/"; fusermount3 -uz "$m" 2>/dev/null; } || :
    fi
    rm -rf --one-file-system "$work"
}
trap clean_up EXIT
trap 'exit 1' HUP INT TERM
fail() {
    echo "FAIL ($mode): $*"
    [ ! -s "$work/err" ] || { echo "stderr:"; head -n 20 "$work/err"; }
    [ ! -s "$work/out" ] || { echo "stdout:"; head -n 20 "$work/out"; }
    exit 1
}

# The project that every test starts with.
cp -r "$here/example/demo" "$base"; rm -f "$base/demo"
i=$base/include/demo s=$base/src/demo
mkdir "$base/src/lib_1" "$base/include/lib_1"
printf '// ccoup\n#include "lib_1/function_one.h"\nint one(void) { return 1; }\n' > "$base/src/lib_1/function_one.c"
printf '// ccoup\n#pragma once\nint one(void);\n' > "$base/include/lib_1/function_one.h"
printf '// ccoup\n#pragma once\nenum mode { MODE_A, MODE_B };\n' > "$i/enum_mode.h"
printf '// ccoup\n#include "demo/function_get_mode.h"\n#include "demo/enum_mode.h"\nint get_mode(void) { return MODE_A; }\n' > "$s/function_get_mode.c"
printf '// ccoup\n#pragma once\nint get_mode(void);\n' > "$i/function_get_mode.h"
# The first line of a view ends with "not mounted" and a hash, so this is a tricky name.
printf '// ccoup\n#pragma once\nstatic int mounted(void) { return 1; }\n' > "$s/function_mounted.h"
printf '// ccoup\n#pragma once\n#include "function_mounted.h"\nstatic int is_mounted(void) { return mounted(); }\n' > "$s/function_is_mounted.h"
# And this is the longest that there can be a view of. It has more than 9 users.
long=LONG_$(printf '%0239d' 0)
long2=LONG_$(printf '%0239d' 1)
printf '// ccoup\n#pragma once\nenum long_names { %s };\n' "$long" > "$i/enum_long_names.h"
for k in 1 2 3 4 5 6 7 8 9 10; do
    printf '// ccoup\n#pragma once\n#include "demo/enum_long_names.h"\nstatic int long_%s(void) { return %s; }\n' $k "$long" > "$s/function_long_$k.h"
done
cat > "$base/src/unmanaged/um.c" <<'END'
#include "um.h"
struct pick { int a; };
#if WITH_PICK
int pick(void) { return 1; }
#endif
int um_twice(int x) { return x * 2; }
int um_four(void) { return um_twice(2); }
#ifdef EXTRA
int extra(void) { return 1; }
#endif
END
echo '#define WITH_PICK 0' > "$base/src/unmanaged/um.h"

fresh() { # a new copy of the project, with nothing mounted
    unmount
    n=$((n + 1))
    mkdir "$work/$n"
    p=$work/$n/demo
    cp -r "$base" "$p"
}
mount_it() {
    m=$work/$n/mnt
    mkdir -p "$m"
    "$c" "$p" "$m" "$@" || fail "mount"
}
unmount() {
    [ -n "$m" ] || return 0
    fusermount3 -u "$m" || fail "unmount"
    tries=0
    while pgrep -f "^$c [^ ]* $m" > /dev/null; do
        tries=$((tries + 1))
        [ $tries -lt 300 ] || { pkill -KILL -f "^$c [^ ]* $m"; fail "still running after it was unmounted"; }
        sleep 0.1
    done
    m=
}
start() { # a new copy, mounted if this is the round with a mount
    fresh
    [ $mode = none ] || mount_it
}
q() { "$c" query "$p" "$@" > "$work/v.c" 2> "$work/err" || fail "query $*"; }
id() { sed -n '1s/^.. ccoup view \([0-9a-f]\{8\}\): .*/\1/p' "$1"; }
body() { tail -n +2 "$1"; }
edit() { sed -i "$1" "${2:-$work/v.c}"; }
cut_block() { edit "/^\/\/ ccoup $1\$/,/^}/d"; } # and its text
keep() { rm -rf "$work/before"; mkdir "$work/before"; cp -r "$p/src" "$p/include" "$work/before"; }
same() { # same <what>: the project is as keep() found it
    for d in src include; do
        diff -r "$work/before/$d" "$p/$d" > "$work/diff" || { cat "$work/diff"; fail "$1: files changed"; }
    done
    [ -z "$(find "$p/" -xdev -name '*.ccoup-new')" ] || fail "$1: temporary files left"
}
save() { # save [<word>...]: without words, the file v.c
    keep
    [ $# -gt 0 ] || set -- "$work/v.c"
    status=0
    timeout 60 "$c" save "${given:-$p}" "$@" > "$work/out" 2> "$work/err" < /dev/null || status=$?
}
save_stdin() {
    keep
    status=0
    timeout 60 "$c" save "$p" > "$work/out" 2> "$work/err" < "$work/v.c" || status=$?
}
changes() { # what is different since keep(), as a report has it
    { (cd "$work/before" && find src include -type f); (cd "$p" && find src include -type f); } | sort -u |
        while read -r f; do
            if [ ! -e "$work/before/$f" ]; then echo "new $f"
            elif [ ! -e "$p/$f" ]; then echo "deleted $f"
            elif ! cmp -s "$work/before/$f" "$p/$f"; then echo "changed $f"
            fi
        done | sort
}
saved() { # saved <what>: and the report is right
    [ $status -eq 0 ] || fail "$1: status $status"
    [ ! -s "$work/err" ] || fail "$1: a message although it was saved"
    changes > "$work/want_report"
    grep -v '^error ' "$work/out" | sort | diff -u "$work/want_report" - || fail "$1: wrong report"
}
report() { # report <what> <lines>: exactly these
    saved "$1"
    printf '%s\n' "$2" | sort > "$work/want_report"
    sort "$work/out" | diff -u "$work/want_report" - || fail "$1: another report"
}
report_changed() { # report_changed <what> <file>: only that, next to any errors
    saved "$1"
    [ "$(grep -v '^error ' "$work/out")" = "changed $2" ] || fail "$1: another report"
}
um_error() { # um_error <what> <line> [<name>]: um.c is saved, with an error for what is in that line
    report_changed "$1" src/unmanaged/um.c
    grep "^error unmanaged function um.c:$2-um.c:$2: ." "$work/out" | grep -qw -- "${3:-.*}" || fail "$1: error not told"
}
um_user() { # unmanaged code that includes the header of vec_push by hand, in line 2
    cat << 'END'
#include "demo/struct_vec.h"
#include "demo/function_vec_push.h"
void um_old(struct vec *);
void um(struct vec *v) { um_old(v); }
/* keep */
void um_old(struct vec *v) { vec_push(v, 1); }
int after;
END
}
no_header() { # no_header <what> <name>: user.c is saved, with one error, about the header of that function
    saved "$1"
    grep '^error ' "$work/out" > "$work/a" || fail "$1: missing header not told"
    [ "$(wc -l < "$work/a")" -eq 1 ] || fail "$1: other errors"
    grep '^error src/unmanaged/user.c: line 2: ' "$work/a" | grep "demo/function_$2.h" | grep -q 'check' ||
        fail "$1: wrong error for a missing header"
}
refused() { # refused <what> [<pattern in the reason>]
    [ $status -eq 1 ] || fail "$1: status $status"
    [ -s "$work/err" ] || fail "$1: no reason"
    grep -qi -- "${2:-.}" "$work/err" || fail "$1: wrong reason, not: $2"
    same "$1"
}
refused_quietly() { # the same, and no view is printed
    refused "$@"
    [ ! -s "$work/out" ] || fail "$1: there is output"
}
shows_current() { # shows_current <what> <query>...: the view as it is now was printed
    what=$1
    shift
    grep -qF -- "$*" "$work/err" || fail "$what: the message does not say that this is $*"
    cp "$work/out" "$work/current"
    head -n 1 "$work/current" | grep -q "^// ccoup view [0-9a-f]\{8\}: $* (" || fail "$what: not the view of $*"
    q "$@"
    body "$work/v.c" > "$work/a"; body "$work/current" | diff -u "$work/a" - || fail "$what: not the current view"
    if [ -z "$m" ]; then
        cmp "$work/v.c" "$work/current" || fail "$what: not what query prints"
    else
        head -n 1 "$work/current" | grep -q 'not mounted' && fail "$what: not a view of the mount"
    fi
    cp "$work/current" "$work/v.c"
}

# --- Ids of views that are printed without a mount.

first_line='^// ccoup view [0-9a-f]{8}: depends_on vec_push \(2 declarations\), not mounted [0-9a-f]{8}$'
fresh
q depends_on vec_push; cp "$work/v.c" "$work/one"
head -n 1 "$work/one" | grep -Eq "$first_line" || fail "first line: $(head -n 1 "$work/one")"
[ "$(id "$work/one")" != 00000000 ] || fail "no content id"
again() { q depends_on vec_push; cmp "$work/one" "$work/v.c" || fail "another id $1"; }
again "from the cache"
touch "$p"/src/*/* "$p"/include/*/*; again "after touch"
rm "$p/.ccoup-cache.db"; again "without the cache"
cp -p "$p/src/demo/function_vec_push.c" "$work/push.c"
edit 's/vec_pushes++/vec_pushes += 1/' "$p/src/demo/function_vec_push.c"
q depends_on vec_push; [ "$(id "$work/v.c")" != "$(id "$work/one")" ] || fail "same id after a change"
cat "$work/push.c" > "$p/src/demo/function_vec_push.c"; again "after putting a file back"

# These two show the same declarations.
q prefix vec_pushe; cp "$work/v.c" "$work/a"
q prefix vec_pushes
body "$work/a" > "$work/b"; body "$work/v.c" | cmp - "$work/b" || fail "the test needs two queries that show the same"
[ "$(id "$work/a")" != "$(id "$work/v.c")" ] || fail "same id for another query"

q depends_on vec_push -DOTHER
[ "$(id "$work/v.c")" != "$(id "$work/one")" ] || fail "same id with other -D options"
body "$work/one" > "$work/b"; body "$work/v.c" | cmp - "$work/b" || fail "-DOTHER should change nothing else"

# A header that is not in the view decides what is in it. Saving the old text must not
# take the new declaration for one that was left out.
fresh
q depends_on pick; cp "$work/v.c" "$work/one"
grep -q 'struct pick' "$work/one" || fail "the test needs a view of pick"
grep -q 'int pick' "$work/one" && fail "the test needs pick to be left out"
echo '#define WITH_PICK 1' > "$p/src/unmanaged/um.h"
q depends_on pick; grep -q 'int pick' "$work/v.c" || fail "the test needs pick in the view"
[ "$(id "$work/v.c")" != "$(id "$work/one")" ] || fail "same id although a header added a declaration"
save "$work/one"; refused "a header added a declaration" 'changed'
shows_current "a header added a declaration" depends_on pick

# --- The same result as when the view is written to a mount.

edit_new() { # a declaration at the end
    printf '\n// ccoup demo function vec_pop\nint vec_pop(struct vec *v)\n{\n    return v->data[--v->len];\n}\n' >> "$work/v.c"
}
scenario() { # scenario <what> "<query>" <command that edits v.c> [<file that has to be there after it>]
    mode=cat
    fresh; mount_it; keep
    q $2; $3 || fail "$1: edit"
    cat "$work/v.c" > "$m/query/prefix/_.c" || fail "$1: save by writing: $(cat "$m"/query/failed/*/reason)"
    unmount
    rm -rf "$work/want"; mkdir "$work/want"; cp -r "$p/src" "$p/include" "$work/want"
    [ -n "$(changes)" ] || fail "$1: the test changes nothing"
    [ -z "${4:-}" ] || [ -f "$p/$4" ] || fail "$1: the test should make $4"
    for mode in none mount; do
        for how in save save_stdin; do
            start
            q $2; $3
            $how; saved "$1 with $how"
            for d in src include; do
                diff -ru "$work/want/$d" "$p/$d" || fail "$1 with $how: not the same as by writing"
            done
        done
    done
}
e_body() { edit 's/vec_pushes++/vec_pushes += 1/'; }
e_code() { edit 's/^void vec_push(/void vec_add(/'; }
e_name() { edit 's/\bvec_push\b/vec_add/g'; }
e_constant() { edit 's/\bMODE_A\b/MODE_X/g'; }
e_long() { edit "s/$long/$long2/g"; }
e_mounted() { edit 's/\bmounted\b/embarked/g'; }
e_prefix() { edit 's/vec_/arr_/g'; }
e_module() { edit 's/\bdemo\b/lib_1/g'; }
e_move() { edit 's/^\(.. ccoup\) demo function vec_push$/\1 lib_1 function vec_push/'; }
e_remove() { cut_block 'demo function vec_push'; }
e_um() { edit 's/x \* 2/x + x/'; }
e_um_name() { edit 's/\bum_twice\b/um_double/g'; }
scenario "changed body" 'depends_on vec_push' e_body
scenario "new declaration" 'prefix vec_' edit_new include/demo/function_vec_pop.h
scenario "rename in the code" 'prefix vec_' e_code src/demo/function_vec_add.c
scenario "rename everywhere" 'depends_on vec_push' e_name src/demo/function_vec_add.c
scenario "rename of a constant" 'depends_on MODE_A' e_constant
scenario "rename of a very long name" "depends_on $long" e_long
scenario "rename of \"mounted\"" 'depends_on mounted' e_mounted src/demo/function_embarked.h
scenario "rename of a prefix" 'prefix vec_' e_prefix src/demo/function_arr_push.c
scenario "rename of a module" 'module demo' e_module src/lib_1/function_vec_push.c
scenario "move" 'depends_on vec_push' e_move src/lib_1/function_vec_push.c
scenario "removed target" 'depends_on vec_push' e_remove
scenario "unmanaged code" 'prefix um_' e_um
scenario "rename in unmanaged code" 'depends_on um_twice' e_um_name

# --- Both without a mount and with one.

for mode in none mount; do
    # The report.
    start
    q depends_on vec_push; cp "$work/v.c" "$work/one"
    save; saved "unchanged view"; same "unchanged view"
    [ ! -s "$work/out" ] || fail "a report for an unchanged view"
    e_body; save
    report "changed body" 'changed src/demo/function_vec_push.c'
    q prefix vec_; edit_new; save
    report "new declaration" 'new include/demo/function_vec_pop.h
new src/demo/function_vec_pop.c'
    q depends_on vec_pop; cut_block 'demo function vec_pop'; save
    report "removed declaration" 'deleted include/demo/function_vec_pop.h
deleted src/demo/function_vec_pop.c'

    # Code with an error is saved.
    q depends_on vec_push
    edit 's/vec_pushes += 1;/vec_pushes += ;/'; save
    saved "code with an error"
    grep -q 'vec_pushes += ;' "$p/src/demo/function_vec_push.c" || fail "code with an error not saved"
    grep -q '^changed src/demo/function_vec_push.c$' "$work/out" || fail "no report next to an error"
    grep -q '^error demo function vec_push: line [0-9]*: .' "$work/out" || fail "error not told"
    grep '^error ' "$work/out" | grep -qv '^error demo function vec_push: ' && fail "error for something else"

    q depends_on vec_push
    edit 's/vec_pushes += ;/vec_pushes += nope;/'; save
    report_changed "managed code with an undeclared name" src/demo/function_vec_push.c
    grep -v '^changed ' "$work/out" | grep -v '^error demo function vec_push: .*\bnope\b' && fail "error for something else"
    grep -q '^error ' "$work/out" || fail "undeclared name in managed code not told"

    # So is unmanaged code with an undeclared name. These edits keep the number of lines,
    # and so the markers.
    start
    q depends_on um_twice
    edit 's/x \* 2/x + x/; s/um_twice(2)/um_twice(nope)/'; save # the second one is wrong
    um_error "unmanaged code, right and wrong" 7 nope
    grep '^error ' "$work/out" | grep -qv '^error unmanaged function um.c:7-um.c:7: ' && fail "error for correct unmanaged code"
    start
    q depends_on um_twice
    edit 's/x \* 2/x + x/'; save
    report "correct unmanaged code" 'changed src/unmanaged/um.c'

    # Also if the file had such an error before, so that a repair that fails is seen.
    start
    q depends_on um_twice
    edit 's/x \* 2/x * nope/'; save; um_error "undeclared name" 6 nope
    q depends_on um_twice
    edit 's/nope/nope2/'; save; um_error "another undeclared name" 6 nope2
    q depends_on um_twice
    edit 's/x \* nope2/x + nope2/'; save; um_error "undeclared name that stays" 6 nope2
    q depends_on um_twice
    edit 's/nope2/2/'; save
    report "undeclared name repaired" 'changed src/unmanaged/um.c'

    # An error in a declaration that is not changed is not told, and hides no other.
    start
    edit 's/um_twice(2)/um_twice(old)/' "$p/src/unmanaged/um.c"
    for name in nope old; do # old is used by both then
        q depends_on um_twice
        edit "s/x \* 2/x * $name/"; save; um_error "undeclared name \"$name\" next to an old one" 6 $name
        grep -q '^error unmanaged function um.c:7-' "$work/out" && fail "error for code that was not changed"
        q depends_on um_twice
        edit "s/x \* $name/x * 2/"; save
        report "undeclared name \"$name\" repaired next to an old one" 'changed src/unmanaged/um.c'
    done

    # Nothing is shown of unmanaged files with a syntax error, or whose header has one.
    start
    q prefix um_; cp "$work/v.c" "$work/one"
    grep -q '(2 declarations)' "$work/one" || fail "the test needs two declarations"
    cp "$p/src/unmanaged/um.c" "$work/um.c"; cp "$p/src/unmanaged/um.h" "$work/um.h"
    for at in before after header; do
        case $at in
        before) echo 'int um_x um_y;' | cat - "$work/um.c" > "$p/src/unmanaged/um.c" ;;
        after) echo 'int um_x um_y;' | cat "$work/um.c" - > "$p/src/unmanaged/um.c" ;;
        header) echo 'int broken(;' | cat "$work/um.h" - > "$p/src/unmanaged/um.h" ;;
        esac
        for k in 1 2; do # the second time from the cache
            q prefix um_
            head -n 1 "$work/v.c" | grep -q '(0 declarations)' || fail "error $at the code: count"
            printf '\n// ccoup unparsed um.c\n' > "$work/a"
            body "$work/v.c" | diff -u "$work/a" - || fail "error $at the code: shown"
        done
        cat "$work/um.c" > "$p/src/unmanaged/um.c"; cat "$work/um.h" > "$p/src/unmanaged/um.h"
        q prefix um_
        body "$work/one" > "$work/a"; body "$work/v.c" | diff -u "$work/a" - || fail "error $at the code: not back after repair"
    done

    # A save that would make one is refused, as is everything else in it. The same view is
    # saved after a repair.
    start
    um_user > "$p/src/unmanaged/user.c"
    q depends_on um_twice; cp "$work/v.c" "$work/one"
    edit 's/x \* 2/x * /'
    for k in 1 2; do
        save; refused_quietly "syntax error" 'unmanaged function um.c:6-um.c:6: line 6: .'
    done
    save_stdin; refused_quietly "syntax error from standard input" 'unmanaged function um.c:6-um.c:6: line 6: .'
    cp "$work/one" "$work/v.c" # the marker is that in the text, the line that in the new file
    edit 's/x \* 2/\n    x\n    * 2/; s/um_twice(2)/um_twice(2) + /'
    save; refused_quietly "syntax error further down" 'unmanaged function um.c:7-um.c:7: line 9: .'
    cp "$work/one" "$work/v.c" # found in the declaration after it
    edit 's/x \* 2; }/x * 2;/'
    save; refused_quietly "missing brace" 'src/unmanaged/um.c: line 7: .'
    grep -q "$work/tmp" "$work/err" && fail "path of a temporary file in the reason"
    cp "$work/one" "$work/v.c"
    edit 's/x \* 2/x * 3/'; save
    report "syntax error repaired" 'changed src/unmanaged/um.c'
    q depends_on vec_push; e_body; cp "$work/v.c" "$work/one"
    edit 's/vec_push(v, 1)/vec_push(v, )/'
    save; refused_quietly "syntax error next to correct managed code" 'unmanaged function user.c:[0-9]*-user.c:[0-9]*: line [0-9]*: .'
    save "$work/one"; report "correct managed code" 'changed src/demo/function_vec_push.c'

    # The error can also be in code that the save does not change.
    start
    printf 'typedef int num;\nint use_num(num n) { return n; }\nint late_num(num n);\n' > "$p/src/unmanaged/ty.c"
    q depends_on num; cp "$work/v.c" "$work/one"
    edit '/^.. ccoup unmanaged typedef ty.c:1-ty.c:1$/,/^typedef/d'
    grep -q '^typedef' "$work/v.c" && fail "the test needs the typedef to be left out"
    save; refused_quietly "typedef removed" 'src/unmanaged/ty.c: line [0-9]*: .'
    cp "$work/one" "$work/v.c"; edit 's/\bnum\b/count/g' # but not in the prototype, which is not shown
    save; refused_quietly "typedef renamed" 'src/unmanaged/ty.c: line 3: .'

    # It is checked with the rest of the save: cnt_t comes with the new include of num_t.
    start
    printf '// ccoup\n#pragma once\ntypedef int cnt_t;\n' > "$p/include/demo/typedef_cnt_t.h"
    printf '// ccoup\n#pragma once\ntypedef int num_t;\n' > "$p/include/demo/typedef_num_t.h"
    printf '#include "demo/typedef_num_t.h"\nint um_num(num_t n) { return n; }\n' > "$p/src/unmanaged/num.c"
    q depends_on num_t; cp "$work/v.c" "$work/one"
    edit 's/{ return n; }/{ cnt_t c = n; return c; }/'
    save; refused_quietly "cnt_t is unknown" 'unmanaged function num.c:2-num.c:2: line 2: .'
    edit 's/^typedef int num_t;/typedef cnt_t num_t;/'
    save; report "managed typedef and code that needs it" 'changed include/demo/typedef_num_t.h
changed src/unmanaged/num.c'

    # A hand-written #include of a header that the save takes away stays, and is told.
    start
    um_user > "$p/src/unmanaged/user.c"
    q depends_on vec_push; e_name; save
    no_header "rename with a header included by hand" vec_push
    grep -qx 'new src/demo/function_vec_add.c' "$work/out" || fail "not renamed"
    grep -q 'vec_add(v, 1)' "$p/src/unmanaged/user.c" || fail "unmanaged user not changed"
    if [ $mode = mount ]; then # the same view can be saved again
        edit 's/\bvec_add\b/vec_more/g'; save
        no_header "renamed again" vec_push
    else
        q depends_on vec_add
    fi
    q prefix um_old
    grep -q '(0 declarations)' "$work/v.c" && grep -qx '// ccoup unparsed user.c' "$work/v.c" ||
        fail "shown although a header is missing"

    # Headers elsewhere in the project, and outside it.
    start
    echo 'typedef int x_t;' > "$p/x.h"; cp "$p/x.h" "$work/$n/y.h"
    mkdir "$p/extra"; cp "$p/x.h" "$p/extra/z.h"
    for h in ../../x.h ../../extra/z.h ../../../y.h; do
        printf '#include "%s"\nint rel(x_t a) { return a; }\n' $h > "$p/src/unmanaged/rel.c"
        q prefix rel; grep -q 'return a;' "$work/v.c" || fail "the test needs code that includes $h"
        edit 's/return a/return -a/'; save
        report "correct code with $h" 'changed src/unmanaged/rel.c'
        q prefix rel; edit 's/return -a/return nope/'; save
        report_changed "undeclared name with $h" src/unmanaged/rel.c
        grep -q '^error unmanaged function rel.c:2-rel.c:2: .*\bnope\b' "$work/out" || fail "undeclared name with $h: not told"
        [ "$(grep -c '^error ' "$work/out")" = 1 ] || fail "undeclared name with $h: other errors"
        q prefix rel; edit 's/return nope/return +/'; save
        refused_quietly "syntax error with $h" 'unmanaged function rel.c:2-rel.c:2: line 2: .'
    done

    # They can include a managed header by a relative path. It is checked as the save leaves it.
    num_files() { # num_files <header> <typedef> <body>: num.c gets num_t through that header
        mkdir -p "$p/$(dirname $1)"
        { printf '// ccoup\n#pragma once\n'; echo 'typedef int cnt_t;'; } > "$p/include/demo/typedef_cnt_t.h"
        { printf '// ccoup\n#pragma once\n'
          case $2 in *cnt_t*) echo '#include "demo/typedef_cnt_t.h"' ;; esac
          echo "$2"; } > "$p/include/demo/typedef_num_t.h"
        echo "#include \"$(dirname $1 | sed 's/[^/]*/../g')/include/demo/typedef_num_t.h\"" > "$p/$1"
        printf '#include "../../%s"\nint um_num(num_t n) %s\n' "$1" "$3" > "$p/src/unmanaged/num.c"
    }
    through() { # the same in a new project, and its view
        start
        num_files "$@"
        q depends_on num_t
        grep -q '^int um_num' "$work/v.c" || fail "the test needs code that includes $1"
    }
    e_cnt() { edit 's/^typedef int num_t;/typedef cnt_t num_t;/; s/{ return n; }/{ cnt_t c = n; return c; }/'; }
    e_no_cnt() { edit 's/^typedef cnt_t num_t;/typedef int num_t;/; s/cnt_t c = n;/cnt_t c = n + 1;/'; }
    e_amount() { edit 's/\bnum_t\b/amount_t/g'; }
    renamed() { # renamed <what>: num_t, with one error line about its old header
        saved "$1"
        grep -qx 'new include/demo/typedef_amount_t.h' "$work/out" || fail "$1: not renamed"
        grep -q '(amount_t n)' "$p/src/unmanaged/num.c" || fail "$1: user not changed"
        grep '^error ' "$work/out" > "$work/a" || fail "$1: missing header not told"
        [ "$(wc -l < "$work/a")" -eq 1 ] || fail "$1: other errors"
        grep '^error [^ ]*: line [0-9]*: ' "$work/a" | grep 'demo/typedef_num_t.h' | grep -q 'check' ||
            fail "$1: wrong error for a missing header"
    }
    for h in extra/z.h extra/deep/z.h; do
        through $h 'typedef int num_t;' '{ return n; }'
        e_cnt
        save; report "code that needs a managed change through $h" 'changed include/demo/typedef_num_t.h
changed src/unmanaged/num.c'
        through $h 'typedef cnt_t num_t;' '{ cnt_t c = n; return c; }'
        e_no_cnt
        save; refused_quietly "code that a managed change breaks through $h" 'unmanaged function num.c:2-num.c:2: line 2: .'
        through $h 'typedef int num_t;' '{ return n; }'
        e_amount
        save; renamed "managed typedef renamed that $h includes"
    done

    # Or by its absolute path, in the file itself or in a header elsewhere.
    absolute() { # absolute <file with that #include> <typedef> <body>
        start
        num_files extra/z.h "$2" "$3"
        mkdir -p "$p/extra"
        if [ $1 = num.c ]; then edit "1s,.*,#include \"$p/include/demo/typedef_num_t.h\"," "$p/src/unmanaged/num.c"
        else echo "#include \"$p/include/demo/typedef_num_t.h\"" > "$p/extra/z.h"; fi
        edit 's/um_num/num_use/' "$p/src/unmanaged/num.c"
        q prefix num_
        grep -q '^int num_use' "$work/v.c" && grep -q '^typedef .* num_t;' "$work/v.c" || fail "the test needs both in the view"
    }
    for h in num.c z.h; do
        absolute $h 'typedef int num_t;' '{ return n; }'
        e_cnt
        save; report "code that needs a managed change by an absolute path in $h" 'changed include/demo/typedef_num_t.h
changed src/unmanaged/num.c'
        absolute $h 'typedef cnt_t num_t;' '{ cnt_t c = n; return c; }'
        e_no_cnt
        save; refused_quietly "code that a managed change breaks by an absolute path in $h" \
            'unmanaged function num.c:2-num.c:2: line 2: .'
    done

    # The old header must not be found through the directory that "save" runs in. The first
    # path would be found from include, the second from each of them.
    for h in demo/typedef_num_t.h ../include/demo/typedef_num_t.h; do
        for d in src include extra; do
            start
            num_files extra/z.h 'typedef int num_t;' '{ return n; }'
            edit "1s,.*,#include \"$h\"," "$p/src/unmanaged/num.c"
            q depends_on num_t
            grep -q '^int um_num' "$work/v.c" || fail "the test needs code that includes $h"
            e_amount
            keep; status=0
            (cd "$p/$d" && timeout 60 "$c" save .. "$work/v.c") > "$work/out" 2> "$work/err" || status=$?
            renamed "typedef renamed from $d that is included as $h"
        done
    done

    # A file has changed since. What is printed then can be saved.
    start
    q depends_on vec_push; cp "$work/v.c" "$work/one"
    cp "$p/src/demo/function_main.c" "$work/main.c"
    edit 's/i < 10/i < 11/' "$p/src/demo/function_main.c"
    e_body; cp "$work/v.c" "$work/two"
    save; refused "stale view" 'changed'
    shows_current "stale view" depends_on vec_push
    grep -q 'i < 11' "$work/v.c" || fail "stale view: old code printed"
    if [ $mode = none ]; then # its id is right again when the file is
        cat "$work/main.c" > "$p/src/demo/function_main.c"
        save "$work/two"; report "files put back" 'changed src/demo/function_vec_push.c'
        q depends_on vec_push
        edit 's/i < 10/i < 11/' "$p/src/demo/function_main.c"
        save; refused "stale again" 'changed'
        shows_current "stale again" depends_on vec_push
        edit 's/vec_pushes += 1/vec_pushes += 2/'
    else
        e_body
    fi
    save; report "view printed by a refused save" 'changed src/demo/function_vec_push.c'
    grep -q 'i < 11' "$p/src/demo/function_main.c" || fail "the change of someone else is lost"

    # The same save twice.
    start
    q depends_on vec_push; e_body; cp "$work/v.c" "$work/two"
    save; saved "first save"
    save "$work/two"
    if [ $mode = none ]; then
        refused "second save" 'changed'; shows_current "second save" depends_on vec_push
    else
        saved "second save"; same "second save"
    fi
    start
    q depends_on vec_push; e_name; cp "$work/v.c" "$work/two"
    save; saved "first rename"
    save "$work/two"
    if [ $mode = none ]; then
        refused "second rename" 'gone'
    else
        saved "second rename"; same "second rename"
    fi

    # What makes no sense. Twice, as the reason must not be taken for an old one.
    start
    q depends_on vec_push
    printf '\n// ccoup demo function vec_two\nint vec_two(void) { return 2; }\nint vec_three(void) { return 3; }\n' >> "$work/v.c"
    for k in 1 2; do
        save; refused_quietly "two definitions" 'more than one definition'
    done
    save_stdin; refused_quietly "two definitions from standard input" 'more than one definition'
    q depends_on vec_push; edit 1d
    save; refused_quietly "no first line"
    echo 'int x;' > "$work/v.c"
    save; refused_quietly "text that is not a view"
    save_stdin; refused_quietly "text that is not a view from standard input"
    : > "$work/v.c"
    save; refused_quietly "empty input"
    save_stdin; refused_quietly "empty standard input"

    # Wrong calls.
    wrong() { # wrong <what>
        [ $status -eq 2 ] || fail "$1: status $status"
        [ -s "$work/err" ] && [ ! -s "$work/out" ] || fail "$1: wrong output"
        same "$1"
    }
    save "$work/nothing.c"; wrong "a file that is missing"
    q depends_on vec_push; e_body
    save "$work/v.c" x; wrong "too many words"
    save "$work/v.c" --nope=1; wrong "unknown option"
done

# --- Only without a mount.

mode=none
start
for a in 'nope vec_push' 'depends_on' 'depends_on ' 'depends_on ../../x' 'depends_on ../depends_on/vec_push' \
    'prefix ../x' 'module ../demo' 'module nope'; do
    printf '// ccoup view 1a2b3c4d: %s (1 declarations)\n\n// ccoup demo function fresh\nint fresh(void) { return 1; }\n' "$a" > "$work/v.c"
    save; refused_quietly "the query \"$a\""
done

# A new declaration that belongs in the view.
q prefix vec_; e_body; cp "$work/v.c" "$work/two"
printf '// ccoup\n#pragma once\nstatic int vec_zero(void) { return 0; }\n' > "$p/src/demo/function_vec_zero.h"
save "$work/two"; refused "a new declaration" 'changed'; shows_current "a new declaration" prefix vec_

# From a mount that is gone.
fresh; mount_it
q depends_on vec_push; e_body
unmount
save; refused "view from a mount that is gone"
shows_current "view from a mount that is gone" depends_on vec_push
e_body; save; report "view printed for that" 'changed src/demo/function_vec_push.c'

# The -D options come from the cache.
fresh
q prefix extra -DEXTRA
q prefix extra; grep -q 'int extra' "$work/v.c" || fail "the test needs EXTRA from the cache"
edit 's/return 1/return 2/'; save
report "options from the cache" 'changed src/unmanaged/um.c'
q prefix extra; edit 's/return 2/return 3/'
save -DOTHER "$work/v.c"; refused "other -D options" 'changed'

# Of several at the same time, one wins.
for round in 1 2 3 4 5; do
    fresh
    q depends_on vec_push; keep
    for k in 1 2 3 4 5 6 7 8; do sed "s/vec_pushes++/vec_pushes += $k/" "$work/v.c" > "$work/par$k"; done
    [ $round -gt 2 ] || rm -f "$p/.ccoup-cache.db"
    pids=
    for k in 1 2 3 4 5 6 7 8; do
        (
            s=0
            timeout 60 "$c" save "$p" "$work/par$k" > "$work/par$k.out" 2> "$work/par$k.err" || s=$?
            echo $s > "$work/par$k.status"
        ) & pids="$pids $!"
    done
    for j in $pids; do wait "$j"; done
    winner=
    for k in 1 2 3 4 5 6 7 8; do
        case $(cat "$work/par$k.status") in
        0) [ -z "$winner" ] || fail "saves at once: $winner and $k both succeeded"; winner=$k ;;
        1) ;;
        *) fail "saves at once: status $(cat "$work/par$k.status"): $(cat "$work/par$k.err")" ;;
        esac
    done
    [ -n "$winner" ] || fail "saves at once: none succeeded: $(cat "$work/par1.err")"
    grep -q "vec_pushes += $winner;" "$p/src/demo/function_vec_push.c" || fail "saves at once: $winner was overwritten"
    [ "$(changes)" = 'changed src/demo/function_vec_push.c' ] || fail "saves at once: $(changes)"
done

# --- Only with a mount.

mode=mount
# A view that was printed before mounting, also when a name was replaced everywhere.
for e in e_body e_name; do
    fresh
    q depends_on vec_push; $e; cp "$work/v.c" "$work/two"
    mount_it; keep
    ( cat "$work/v.c" > "$m/query/depends_on/vec_push.c" ) 2> /dev/null && fail "view from before mounting written"
    same "view from before mounting written"
    unmount; mount_it
    save "$work/two"; refused "view from before mounting"
    [ ! -e "$m/query/failed/$(id "$work/two")" ] || fail "view from before mounting was written to the mount"
    shows_current "view from before mounting" depends_on vec_push
    e_body; save
    report "view printed for one from before mounting" 'changed src/demo/function_vec_push.c'
done

# An id that the mount has forgotten. The reason says what is shown instead.
start
q depends_on vec_push; e_body; cp "$work/v.c" "$work/one"
q depends_on vec_push; e_name; cp "$work/v.c" "$work/two"
k=0
while [ $k -lt 500 ]; do head -c 1 "$m/query/prefix/nothing.c" > /dev/null; k=$((k + 1)); done
save "$work/one"; refused "forgotten view" 'depends_on vec_push'
shows_current "forgotten view" depends_on vec_push
save "$work/two"; refused "forgotten view with another name" 'depends_on vec_add'
shows_current "forgotten view with another name" depends_on vec_add

# A declaration that was removed comes back.
start
q depends_on vec_push; cp "$work/v.c" "$work/one"
cut_block 'demo function vec_push'; save; saved "remove"
save "$work/one"; saved "bring back"
for f in 'new include/demo/function_vec_push.h' 'new src/demo/function_vec_push.c'; do
    grep -qx "$f" "$work/out" || fail "bring back: no \"$f\""
done

# The report can be read in the mount, for views saved by writing too.
start
q depends_on vec_push; i=$(id "$work/v.c")
ls "$m/query" | grep -qx saved || fail "saved is not listed"
e_body; cat "$work/v.c" > "$m/query/depends_on/vec_push.c" || fail "write"
r=$m/query/saved/$i/report
echo 'changed src/demo/function_vec_push.c' | diff - "$r" || fail "report in the mount"
( echo x > "$r" ) 2> /dev/null && fail "the report can be written"
( echo x >> "$r" ) 2> /dev/null && fail "the report can be appended to"
rm -f "$r" 2> /dev/null && fail "the report can be deleted"
echo 'int stray;' >> "$work/v.c"
( cat "$work/v.c" > "$m/query/depends_on/vec_push.c" ) 2> /dev/null && fail "two definitions written"
echo 'changed src/demo/function_vec_push.c' | diff - "$r" || fail "report after a refused save"

# Writing a syntax error to the mount is refused too.
write_error() { # write_error <view>: write v.c, and print the name of the error
    timeout 60 python3 -I -c 'import errno, os, sys
data = open(sys.argv[1], "rb").read()
f = os.open(sys.argv[2], os.O_WRONLY | os.O_TRUNC)
try:
    while data:
        data = data[os.write(f, data):]
    os.close(f)
    print("none")
except OSError as e:
    print(errno.errorcode[e.errno])' "$work/v.c" "$m/query/$1.c"
}
start
um_user > "$p/src/unmanaged/user.c"
q depends_on vec_push; e_body; cp "$work/v.c" "$work/one"
edit 's/vec_push(v, 1)/vec_push(v, )/'
keep
[ "$(write_error depends_on/vec_push)" = EINVAL ] || fail "syntax error written: not EINVAL"
same "syntax error written"
grep -q 'unmanaged function user.c:6-user.c:6: line 6: .' "$m/query/failed/$(id "$work/v.c")/reason" ||
    fail "syntax error written: wrong reason"
cp "$work/one" "$work/v.c"
[ "$(write_error depends_on/vec_push)" = none ] || fail "repaired view not written"
[ "$(changes)" = 'changed src/demo/function_vec_push.c' ] || fail "repaired view: $(changes)"

# If a write fails, what came before it is not saved when the file is closed.
start
q depends_on vec_push; e_body
python3 -I -c 'print("/*" + ("x" * 99 + "\n") * 700000 + "*/")' >> "$work/v.c"
keep
[ "$(write_error depends_on/vec_push)" != none ] || fail "a text of 70 MB written"
same "a text of 70 MB written"

# The project can be mounted inside itself. Looking for headers must not lead into the mount.
fresh
m=$p/mnt
mkdir "$m"
"$c" "$p" "$m" || fail "mount inside the project"
inside() { # inside <what>: save, and if that hangs, end the mount, as it would block the rest
    save
    [ $status -ne 124 ] || fail "$1: it hangs"
}
q depends_on um_twice; cp "$work/v.c" "$work/one"
edit 's/x \* 2/x * /'
inside "syntax error, mounted inside"
refused_quietly "syntax error, mounted inside" 'unmanaged function um.c:6-um.c:6: line 6: .'
cp "$work/one" "$work/v.c"; e_um
inside "mounted inside"; report "mounted inside" 'changed src/unmanaged/um.c'

# Or over itself, or over a directory above it, which hides its path. The files are read
# and checked through a directory that was opened before.
for over in demo par up; do
    unmount
    n=$((n + 1))
    mkdir -p "$work/$n/up/par"
    p=$work/$n/up/par/demo
    cp -r "$base" "$p"
    num_files extra/z.h 'typedef int num_t;' '{ return n; }'
    case $over in demo) m=$p ;; par) m=$work/$n/up/par ;; up) m=$work/$n/up ;; esac
    what="mounted over $over"
    : > "$work/err"; : > "$work/out" # what "fail" shows
    exec 9< "$p"
    timeout 60 "$c" "$p" "$m" 9<&- || fail "$what"
    p=/proc/$$/fd/9 given=$m
    look() { timeout 60 cat "$m/query/$1.c" > "$work/v.c" || fail "$what: no view $1"; }
    [ -f "$p/src/unmanaged/um.c" ] && [ ! -e "$p/query" ] || fail "the test needs the project itself"

    # By writing to the mount.
    look depends_on/um_twice; cp "$work/v.c" "$work/one"
    edit 's/x \* 2/x * /'; keep
    [ "$(write_error depends_on/um_twice)" = EINVAL ] || fail "$what: syntax error written: not EINVAL"
    same "$what: syntax error written"
    timeout 60 cat "$m/query/failed/$(id "$work/v.c")/reason" > "$work/err" || fail "$what: no reason"
    grep -q 'unmanaged function um.c:6-um.c:6: line 6: .' "$work/err" || fail "$what: wrong reason"
    : > "$work/err"
    cp "$work/one" "$work/v.c"; e_um
    [ "$(write_error depends_on/um_twice)" = none ] || fail "$what: repaired view not written"
    [ "$(changes)" = 'changed src/unmanaged/um.c' ] || fail "$what: repaired view: $(changes)"
    grep -q 'x + x' "$p/src/unmanaged/um.c" || fail "$what: repaired view not saved"

    # With the command, which finds the project through the mount.
    look depends_on/um_twice; cp "$work/v.c" "$work/one"
    edit 's/x + x/x + /'
    inside "$what"; refused_quietly "$what: syntax error" 'unmanaged function um.c:6-um.c:6: line 6: .'
    cp "$work/one" "$work/v.c"; edit 's/x + x/x + nope/'
    inside "$what"; um_error "$what: undeclared name" 6 nope
    edit 's/x + nope/x * 4/'
    inside "$what"; report "$what: repaired" 'changed src/unmanaged/um.c'

    # With other changes of the same save, and a header elsewhere in the project.
    look depends_on/num_t; e_cnt
    inside "$what"; report "$what: code that needs a managed change" 'changed include/demo/typedef_num_t.h
changed src/unmanaged/num.c'
    look depends_on/num_t; e_no_cnt
    inside "$what"; refused_quietly "$what: code that a managed change breaks" 'unmanaged function num.c:2-num.c:2: line 2: .'
    [ -z "$(ls -A "$TMPDIR")" ] || fail "$what: temporary files left: $(ls -A "$TMPDIR")"
    unmount
    exec 9<&-
    given=
done

# Files that are made in the mount meanwhile are not lost. Many are made during each save,
# and removed between them.
start
q depends_on um_twice
python3 -I - "$p" "$m" "$work/v.c" <<'END' || fail "files made during saves"
import os, sys, threading
project, mount, view = sys.argv[1:]
text = open(view).read()
bad = []
for turn in range(1, 41):
    done = threading.Event()
    made = [[] for _ in range(4)]
    def make(names, t):
        while not done.is_set() and not bad:
            name = ("note_%d_%d", "include/demo/note_%d_%d.txt")[t % 2] % (t, len(names))
            try:
                with open(os.path.join(mount, name), "w") as f:
                    f.write(name)
                names.append(name)
            except OSError as e:
                bad.append("%s cannot be made: %s" % (name, e))
    threads = [threading.Thread(target=make, args=(made[t], t)) for t in range(4)]
    for t in threads:
        t.start()
    try:
        with open(mount + "/query/depends_on/um_twice.c", "w") as f:
            f.write(text.replace("x * 2", "x * %d" % (turn + 2)))
    except OSError as e:
        bad.append("save %d: %s" % (turn, e))
    done.set()
    for t in threads:
        t.join()
    for name in sum(made, []):
        try:
            with open(os.path.join(project, name)) as f:
                if f.read() != name:
                    bad.append(name + " has lost its text")
        except OSError:
            bad.append(name + " is not in the project")
    if bad:
        sys.exit("\n".join(bad[:5]))
    for name in sum(made, []):
        os.unlink(os.path.join(mount, name))
END
grep -q 'x \* 42;' "$p/src/unmanaged/um.c" || fail "not saved while files were made"
unmount
[ -z "$(ls -A "$TMPDIR")" ] || fail "temporary files left: $(ls -A "$TMPDIR")"
echo "save: all tests passed"
