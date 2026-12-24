#!/bin/sh
# Checks `ccoup save --check` and /query/check: finding out what a save would do, without
# changing anything. Without a mount (none) and with one (mount), and for views with settings.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
c=$here/ccoup base=$work/base
m= n=0 mode=none status=0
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
    echo "FAIL ($mode${set:+, $set}): $*"
    [ ! -s "$work/err" ] || { echo "stderr:"; head -n 20 "$work/err"; }
    [ ! -s "$work/out" ] || { echo "stdout:"; head -n 20 "$work/out"; }
    exit 1
}
set=

# The project that every test starts with.
cp -r "$here/example/demo" "$base"; rm -f "$base/demo"
i=$base/include/demo s=$base/src/demo
mkdir "$base/src/lib_1" "$base/include/lib_1"
printf '// ccoup\n#include "lib_1/function_one.h"\nint one(void) { return 1; }\n' > "$base/src/lib_1/function_one.c"
printf '// ccoup\n#pragma once\nint one(void);\n' > "$base/include/lib_1/function_one.h"
printf '// ccoup\n#pragma once\nenum mode { MODE_A, MODE_B };\n' > "$i/enum_mode.h"
printf '// ccoup\n#include "demo/function_get_mode.h"\n#include "demo/enum_mode.h"\nint get_mode(void) { return MODE_A; }\n' > "$s/function_get_mode.c"
printf '// ccoup\n#pragma once\nint get_mode(void);\n' > "$i/function_get_mode.h"
# Another user of vec_push, which a prefix view of vec_ shows, and main does not.
printf '// ccoup\n#include "demo/function_vec_fill.h"\n#include "demo/function_vec_push.h"\nvoid vec_fill(struct vec *v) { vec_push(v, 1); }\n' > "$s/function_vec_fill.c"
printf '// ccoup\n#pragma once\n#include "demo/struct_vec.h"\nvoid vec_fill(struct vec *v);\n' > "$i/function_vec_fill.h"
# Two functions that use each other.
printf '// ccoup\n#include "demo/function_ping.h"\n#include "demo/function_pong.h"\nint ping(int n) { return n ? pong(n - 1) : 0; }\n' > "$s/function_ping.c"
printf '// ccoup\n#pragma once\nint ping(int n);\n' > "$i/function_ping.h"
printf '// ccoup\n#include "demo/function_pong.h"\n#include "demo/function_ping.h"\nint pong(int n) { return n ? ping(n - 1) : 1; }\n' > "$s/function_pong.c"
printf '// ccoup\n#pragma once\nint pong(int n);\n' > "$i/function_pong.h"
# A managed typedef that unmanaged code includes by hand.
printf '// ccoup\n#pragma once\ntypedef int num_t;\n' > "$i/typedef_num_t.h"
printf '#include "demo/typedef_num_t.h"\nint um_num(num_t n) { return n; }\n' > "$base/src/unmanaged/num.c"
cat > "$base/src/unmanaged/um.c" <<'END'
#include "um.h"
int um_twice(int x) { return x * 2; }
int um_four(void) { return um_twice(2); }
END
echo '#define UM 1' > "$base/src/unmanaged/um.h"
# Unmanaged code that includes the header of vec_push by hand, in line 2.
cat > "$base/src/unmanaged/user.c" <<'END'
#include "demo/struct_vec.h"
#include "demo/function_vec_push.h"
void um_old(struct vec *);
void um(struct vec *v) { um_old(v); }
/* keep */
void um_old(struct vec *v) { vec_push(v, 1); }
int after;
int vec_user(struct vec *v) { vec_push(v, 2); return 0; }
END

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
    "$c" "$p" "$m" || fail "mount"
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
options() { for kv in $1; do printf ' --%s' "$kv"; done; }
q() { # q <query>...: the view, with the settings of this round, in v.c
    "$c" query "$p" "$@" $(options "$set") > "$work/v.c" 2> "$work/err" || fail "query $* $(options "$set")"
}
id() { sed -n '1s/^.. ccoup view \([0-9a-f]\{8\}\): .*/\1/p' "$1"; }
edit() { sed -i "$1" "${2:-$work/v.c}"; }
cut_block() { edit "/^\/\/ ccoup $1\$/,/^}/d"; } # and its text
keep() { rm -rf "$work/before"; mkdir "$work/before"; cp -r "$p/src" "$p/include" "$work/before"; }
changes() { # what is different since keep(), as a report has it
    { (cd "$work/before" && find src include -type f); (cd "$p" && find src include -type f); } | sort -u |
        while read -r f; do
            if [ ! -e "$work/before/$f" ]; then echo "new $f"
            elif [ ! -e "$p/$f" ]; then echo "deleted $f"
            elif ! cmp -s "$work/before/$f" "$p/$f"; then echo "changed $f"
            fi
        done | sort
}
snap() { # snap <file>: every file and directory of the project, with its time and text, but the cache
    (cd "$p" && find . -xdev -mindepth 1 ! -name '.ccoup-cache.db*' -printf '%y %p %s %T@\n' | sort &&
        find . -xdev -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort) > "$1"
}
save() { # save [<word>...]: without words, the file v.c
    keep
    [ $# -gt 0 ] || set -- "$work/v.c"
    status=0
    timeout 60 "$c" save "$p" "$@" > "$work/out" 2> "$work/err" < /dev/null || status=$?
}
check() { # check [<word>...]: the same with --check, and what the project was before, in snap
    keep
    snap "$work/snap"
    [ $# -gt 0 ] || set -- "$work/v.c"
    status=0
    timeout 60 "$c" save --check "$p" "$@" > "$work/out" 2> "$work/err" < /dev/null || status=$?
}
unchanged() { # unchanged <what>: the check left the project as it was, and nothing in /query/failed
    snap "$work/snap2"
    diff -u "$work/snap" "$work/snap2" > "$work/diff" || { cat "$work/diff"; fail "$1: the check changed the project"; }
    [ -z "$(ls -A "$TMPDIR")" ] || fail "$1: temporary files left: $(ls -A "$TMPDIR")"
    if [ -n "$m" ]; then
        k=$(sed -n '1s/^.. ccoup view \([^:]*\): .*/\1/p' "$work/v.c")
        case $k in */*|.|..|'') ;; *) [ ! -e "$m/query/failed/$k" ] || fail "$1: the check is in /query/failed" ;; esac
    fi
}
would_save() { # would_save <what>: status 0, a report, and nothing changed
    [ $status -eq 0 ] || fail "$1: status $status"
    [ ! -s "$work/err" ] || fail "$1: a message although it would be saved"
    grep -q '^refused' "$work/out" && fail "$1: refused"
    unchanged "$1"
}
would_refuse() { # would_refuse <what>: status 1, only refused lines, and nothing changed
    [ $status -eq 1 ] || fail "$1: status $status"
    [ -s "$work/out" ] || fail "$1: no reason"
    grep -v '^refused .' "$work/out" && fail "$1: lines that are not reasons"
    unchanged "$1"
}
twice() { # twice <what> <would_save or would_refuse>: the check, twice with the same result, in report
    check; $2 "$1"
    cp "$work/out" "$work/report"
    check; $2 "$1, checked again"
    diff -u "$work/report" "$work/out" || fail "$1: another report the second time"
}
same_as_save() { # same_as_save <what> [<pattern that the report has>]: the save that follows says the same
    save
    [ $status -eq 0 ] || fail "$1: the save after the check: status $status"
    [ -n "$(changes)" ] || fail "$1: the test changes nothing"
    [ -z "${2:-}" ] || grep -q -- "$2" "$work/out" || fail "$1: the test needs \"$2\" in the report"
    diff -u "$work/report" "$work/out" || fail "$1: the check says something else than the save"
}
reasons_of_save() { # reasons_of_save <what>: the save that follows is refused for the reasons of the check
    save
    [ $status -eq 1 ] || fail "$1: the save after the check: status $status"
    grep -v '^printed the view ' "$work/err" | sed 's/^/refused /' > "$work/a"
    diff -u "$work/a" "$work/report" || fail "$1: not the reasons of the save"
}

e_body() { edit 's/vec_pushes++/vec_pushes += 1/'; }
e_new() { printf '\n// ccoup demo function vec_pop\nint vec_pop(struct vec *v)\n{\n    return v->data[--v->len];\n}\n' >> "$work/v.c"; }
e_rename() { edit 's/\bping\b/pinger/g'; }
e_move() { edit 's/^\(.. ccoup\) demo function vec_push$/\1 lib_1 function vec_push/'; }
e_remove() { cut_block 'demo function vec_push'; }
e_um() { edit 's/x \* 2/x + x/'; }
e_um_nope() { edit 's/x \* 2/x * nope/'; }
e_name() { edit 's/\bvec_push\b/vec_add/g'; }
e_calls() { edit 's/\bvec_push(/vec_add(/g'; } # but not in the marker
e_error() { edit 's/vec_pushes++;/vec_pushes += ;/'; }
e_own() { edit 's/^void vec_push(/void vec_add(/'; }

for mode in none mount; do
    for set in '' users=signature; do
        # 1, 2, 3 and 5. Each kind of save: the check says what the save then does, and changes nothing.
        kind() { # kind <what> "<query>" <edit> <pattern that the report has>
            start
            q $2; $3
            twice "$1" would_save
            same_as_save "$1" "$4"
        }
        kind "changed body" 'depends_on vec_push' e_body '^changed src/demo/function_vec_push.c$'
        kind "new declaration" 'prefix vec_' e_new '^new src/demo/function_vec_pop.c$'
        kind "rename" 'depends_on ping' e_rename '^new src/demo/function_pinger.c$'
        kind "move" 'depends_on vec_push' e_move '^new src/lib_1/function_vec_push.c$'
        kind "removed target" 'depends_on vec_push' e_remove '^deleted src/demo/function_vec_push.c$'
        kind "unmanaged code" 'prefix um_' e_um '^changed src/unmanaged/um.c$'
        kind "unmanaged code with an undeclared name" 'depends_on um_twice' e_um_nope \
            '^error unmanaged function um.c:2-um.c:2: .*\bnope\b'
        # With users=signature, the unmanaged user is in full in a prefix view, which renames in the code.
        case $set in '') hand='depends_on vec_push' e=e_name ;; *) hand='prefix vec_' e=e_calls ;; esac
        kind "rename of a header that unmanaged code includes by hand" "$hand" $e \
            '^error src/unmanaged/user.c: line 2: .*demo/function_vec_push.h'
        kind "managed code with an error" 'depends_on vec_push' e_error '^error demo function vec_push: line [0-9]*: .'

        # 4. A rename in its own block only: the callers that still use the old name are told,
        # in the view or not, but not for an error that they had before. By the save too.
        for view in 'prefix vec_' 'depends_on vec_push'; do
            what="rename only in its own block, in $view"
            start
            edit 's/^    return 0;$/    return nope_old;/' "$p/src/demo/function_main.c"
            q $view; e_own
            twice "$what" would_save
            for f in main vec_fill; do
                grep -q "^error src/demo/function_$f.c: .*\bvec_push\b" "$work/report" ||
                    fail "$what: no error for $f, which uses vec_push"
            done
            grep 'nope_old' "$work/report" && fail "$what: an error that main had before"
            same_as_save "$what" '^new src/demo/function_vec_add.c$'
        done

        # 6. Refused saves are refused by the check, for the same reasons.
        refused() { # refused <what> "<query>" <command that edits v.c> [<command that makes the view stale>]
            start
            q $2; eval "$3"
            [ -z "${4:-}" ] || eval "$4"
            twice "$1" would_refuse
            reasons_of_save "$1"
        }
        stale() { edit 's/i < 10/i < 11/' "$p/src/demo/function_main.c"; }
        refused "stale view" 'depends_on vec_push' e_body stale
        refused "unknown id" 'depends_on vec_push' "e_body; edit '1s/view [0-9a-f]\{8\}:/view 1a2b3c4d:/'"
        refused "syntax error in unmanaged code" 'depends_on um_twice' "edit 's/x \* 2/x * /'"
        refused "two definitions" 'depends_on vec_push' \
            "printf '\n// ccoup demo function vec_two\nint vec_two(void) { return 2; }\nint vec_three(void) { return 3; }\n' >> \"\$work/v.c\""
        refused "an id that is not hexadecimal" 'depends_on vec_push' "e_body; edit '1s/view [0-9a-f]\{8\}:/view ..\/..\/x:/'"
        refused "text that is not a view" 'depends_on vec_push' "echo 'int x;' > \"\$work/v.c\""
        set_was=$set set=users=signature
        refused "changed block that is not full" 'depends_on vec_push' "edit 's/^int main(void);\$/int main(int argc);/'"
        set=$set_was
        if [ $mode = none ]; then # in a mount, it is the id that counts
            refused "setting that does not exist" 'depends_on vec_push' "e_body; edit '1s/\( ([0-9]* declarations)\)/; colour=full\1/'"
        fi
        # An id of 7 digits does not lead to another path.
        start
        q depends_on vec_push; e_body; edit '1s/view \([0-9a-f]\{7\}\)[0-9a-f]:/view \1:/'
        twice "an id of 7 digits" would_refuse
        [ -z "$m" ] || [ ! -e "$m/query/failed/$(sed -n '1s/^.. ccoup view \([^:]*\):.*/\1/p' "$work/v.c")" ] ||
            fail "an id of 7 digits is in /query/failed"
    done

    # 11. --check can be anywhere after save, and the text can come from standard input.
    start
    q depends_on vec_push; e_body
    for args in "save --check $p $work/v.c" "save $p --check $work/v.c" "save $p $work/v.c --check" "save --check $p"; do
        keep; snap "$work/snap"; status=0
        timeout 60 "$c" $args > "$work/out" 2> "$work/err" < "$work/v.c" || status=$?
        would_save "ccoup $args"
        [ "$(cat "$work/out")" = 'changed src/demo/function_vec_push.c' ] || fail "ccoup $args: wrong report"
    done
    # Called wrongly, or with a file that cannot be read.
    for args in "save --check $p $work/v.c x" "save --check $p $work/nothing.c" "save --check $p $work/v.c --nope=1" \
        "save --check=1 $p $work/v.c" "query $p depends_on vec_push --check" "decls $p src/unmanaged/um.c --check" \
        "deps $p src/unmanaged/um.c --check" "includes $p src/unmanaged/um.c --check" "promote $p --check" \
        "promote $p function say_hello --check" "promote --check $p"; do
        keep; snap "$work/snap"; status=0
        timeout 60 "$c" $args > "$work/out" 2> "$work/err" < /dev/null || status=$?
        [ $status -eq 2 ] || fail "ccoup $args: status $status"
        [ -s "$work/err" ] && [ ! -s "$work/out" ] || fail "ccoup $args: wrong output"
        unchanged "ccoup $args"
    done
done

# --- Only with a mount.

mode=mount set=
write_error() { # write_error <file> <path>: write the file there, and print the name of the error
    timeout 60 python3 -I -c 'import errno, os, sys
data = open(sys.argv[1], "rb").read()
f = os.open(sys.argv[2], os.O_WRONLY | os.O_TRUNC)
try:
    while data:
        data = data[os.write(f, data):]
    os.close(f)
    print("none")
except OSError as e:
    print(errno.errorcode[e.errno])' "$1" "$2"
}

# 7. A removed target comes back: the check has it as new, and leaves it out of the project.
brings_back() { # brings_back <what> <query> <block that is cut> <command that edits v.c> <file that comes back>
    start
    q $2; cp "$work/v.c" "$work/one"
    cut_block "$3"
    case $3 in *' enum '*|*' typedef '*) edit "/^.. ccoup $3\$/,/;\$/d" ;; esac
    save; [ $status -eq 0 ] || fail "$1: remove: status $status"
    [ ! -e "$p/$5" ] || fail "$1: the test needs $5 removed"
    cp "$work/one" "$work/v.c"; eval "$4"
    twice "$1" would_save
    grep -qx "new $5" "$work/report" || fail "$1: $5 is not new"
    [ ! -e "$p/$5" ] || fail "$1: $5 is there after the check"
    same_as_save "$1"
    [ -f "$p/$5" ] || fail "$1: the save does not bring back $5"
}
brings_back "brought back" 'depends_on vec_push' 'demo function vec_push' : src/demo/function_vec_push.c
grep -qx 'new include/demo/function_vec_push.h' "$work/report" || fail "brought back: its header is not new"
brings_back "brought back and changed" 'depends_on vec_push' 'demo function vec_push' e_body src/demo/function_vec_push.c
grep -q 'vec_pushes += 1' "$p/src/demo/function_vec_push.c" || fail "brought back and changed: not changed"
brings_back "brought back and renamed" 'depends_on vec_push' 'demo function vec_push' e_own src/demo/function_vec_add.c
brings_back "enum brought back, and a user of its constants changed" 'depends_on mode' 'demo enum mode' \
    "edit 's/return MODE_A/return MODE_B/'" include/demo/enum_mode.h
grep -qx 'changed src/demo/function_get_mode.c' "$work/report" || fail "enum brought back: its user is not changed"
brings_back "brought back, and what it uses renamed" 'depends_on ping' 'demo function ping' \
    "edit 's/\bpong\b/pang/g'" src/demo/function_ping.c
[ -f "$p/src/demo/function_pang.c" ] || fail "brought back, and what it uses renamed: not renamed"
grep -q 'pang(n - 1)' "$p/src/demo/function_ping.c" || fail "brought back, and what it uses renamed: not changed"

# 15. The check of unmanaged code sees what comes back in the same save.
start
q depends_on num_t; cp "$work/v.c" "$work/one"
grep -q '^int um_num(num_t n)' "$work/one" || fail "the test needs um_num in the view of num_t"
edit '/^.. ccoup demo typedef num_t$/,/^typedef/d; s/um_num(num_t n)/um_num(int n)/'
save; [ $status -eq 0 ] || fail "typedef removed: status $status"
[ ! -e "$p/include/demo/typedef_num_t.h" ] || fail "the test needs the typedef removed"
cp "$work/one" "$work/v.c"; edit 's/{ return n; }/{ return n + 1; }/'
twice "typedef brought back, with unmanaged code that uses it" would_save
grep '^error ' "$work/report" && fail "typedef brought back: an error for unmanaged code that uses it"
grep -qx 'new include/demo/typedef_num_t.h' "$work/report" || fail "typedef brought back: not new"
same_as_save "typedef brought back, with unmanaged code that uses it" '^changed src/unmanaged/num.c$'
[ -f "$p/include/demo/typedef_num_t.h" ] || fail "typedef brought back: not there after the save"

# 12. A save that would bring back a declaration, but is refused for another reason, changes nothing.
for e in two_definitions syntax_error; do
    start
    q depends_on vec_push; cp "$work/v.c" "$work/one"
    cut_block 'demo function vec_push'; save; [ $status -eq 0 ] || fail "remove: status $status"
    cp "$work/one" "$work/v.c"
    case $e in
    two_definitions) printf '\n// ccoup demo function vec_two\nint vec_two(void) { return 2; }\nint vec_three(void) { return 3; }\n' >> "$work/v.c" ;;
    syntax_error) edit '/^void um_old(struct vec \*v) {/s/; }/ }/' ;;
    esac
    cmp -s "$work/one" "$work/v.c" && fail "the test changes nothing"
    twice "brought back, and refused for $e" would_refuse
    reasons_of_save "brought back, and refused for $e"
    [ -z "$(changes)" ] || { changes; fail "a refused save that would bring back a declaration changed files"; }
done

# 4. The callers are told in /query/saved/<id>/report too.
start
q prefix vec_; e_own
cat "$work/v.c" > "$m/query/prefix/vec_.c" || fail "rename only in its own block: save by writing"
for f in main vec_fill; do
    grep -q "^error src/demo/function_$f.c: .*\bvec_push\b" "$m/query/saved/$(id "$work/v.c")/report" ||
        fail "rename only in its own block, by writing: no error for $f in the report"
done

# 9 and 10. In the mount: /query/check/<id>.c and /query/checked/<id>/report.
start
ls "$m/query" > "$work/a"
grep -qx check "$work/a" && grep -qx checked "$work/a" || fail "ls query: $(cat "$work/a")"
for d in users=signature targets=marker/users=signature; do
    ls "$m/query/$d" > "$work/a"
    grep -qx 'check\|checked' "$work/a" && fail "ls $d: $(cat "$work/a")"
    for f in check checked; do
        [ ! -e "$m/query/$d/$f" ] || fail "$d/$f exists"
    done
done
for s in '' users=signature; do
    set=$s; start
    q depends_on vec_push; e_body; k=$(id "$work/v.c")
    cf=$m/query/check/$k.c r=$m/query/checked/$k/report
    [ -f "$cf" ] || fail "no $cf"
    [ -z "$(timeout 10 cat "$cf")" ] || fail "reading $cf gives something"
    snap "$work/snap"
    [ "$(write_error "$work/v.c" "$cf")" = none ] || fail "check by writing"
    unchanged "check by writing"
    echo 'changed src/demo/function_vec_push.c' | diff - "$r" || fail "report of a check by writing"
    keep; check; would_save "check with the command"
    diff -u "$r" "$work/out" || fail "the command does not say what the mount does"
    ( echo x > "$r" ) 2> /dev/null && fail "the report can be written"
    ( echo x >> "$r" ) 2> /dev/null && fail "the report can be appended to"
    rm -f "$r" 2> /dev/null && fail "the report can be deleted"
    save; [ $status -eq 0 ] || fail "save after a check by writing: status $status"
    [ "$(cat "$work/out")" = 'changed src/demo/function_vec_push.c' ] || fail "save after a check by writing"
done
set=
for k in 1a2b3c4d 1a2b3c4 x; do
    [ ! -e "$m/query/check/$k.c" ] || fail "/query/check/$k.c exists"
done
# A view that was not read in this mount.
q depends_on vec_push; e_body; cp "$work/v.c" "$work/one"
unmount; mount_it
[ ! -e "$m/query/check/$(id "$work/one").c" ] || fail "check of a view from before mounting exists"
check "$work/one"; would_refuse "view from before mounting"
cp "$work/out" "$work/report"; save "$work/one"; reasons_of_save "view from before mounting"
# A stale view of more than 4096 bytes: the check succeeds, and is not in /query/failed.
start
q depends_on vec_push; e_body
python3 -I -c 'print("    /*" + "x" * 99 + "\n" + ("     " + "x" * 99 + "\n") * 60 + "     */")' > "$work/big"
edit "/^    vec_pushes += 1;/r $work/big"
[ "$(wc -c < "$work/v.c")" -gt 4096 ] || fail "the test needs a view of more than 4096 bytes"
k=$(id "$work/v.c")
edit 's/i < 10/i < 11/' "$p/src/demo/function_main.c"
snap "$work/snap"
[ "$(write_error "$work/v.c" "$m/query/check/$k.c")" = none ] || fail "stale check by writing: closing fails"
unchanged "stale check by writing"
[ ! -e "$m/query/failed/$k" ] || fail "stale check by writing is in /query/failed"
grep -q '^refused .' "$m/query/checked/$k/report" || fail "stale check by writing: not refused"
grep -v '^refused .' "$m/query/checked/$k/report" && fail "stale check by writing: lines that are not reasons"
# A first line with another id makes closing fail.
q depends_on vec_push; k1=$(id "$work/v.c")
q depends_on vec_fill; e_body; k2=$(id "$work/v.c")
[ "$k1" != "$k2" ] || fail "the test needs two ids"
snap "$work/snap"
[ "$(write_error "$work/v.c" "$m/query/check/$k1.c")" = EINVAL ] || fail "another id: not EINVAL"
unchanged "another id"
unmount
echo "check: all tests passed"
