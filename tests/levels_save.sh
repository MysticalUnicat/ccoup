#!/bin/sh
# Checks saving views with settings: by writing to the mount (write), with `ccoup save` in a
# mount (mount), and with `ccoup query` and `ccoup save` without one (none).
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
c=$here/ccoup base=$work/base
m= n=0 mode=none status=0 vpath=
export TMPDIR="$work/tmp"
mkdir "$TMPDIR"
clean_up() {
    if [ -n "$m" ]; then
        fusermount3 -u "$m" 2>/dev/null || { pkill -KILL -f "^$c $work/"; fusermount3 -uz "$m" 2>/dev/null; } || :
    fi
    rm -rf --one-file-system "$work"
}
trap clean_up EXIT
trap 'exit 1' HUP INT TERM
fail() {
    echo "FAIL ($mode): $*"
    [ ! -s "$work/err" ] || { echo "reason:"; head -n 20 "$work/err"; }
    [ ! -s "$work/out" ] || { echo "stdout:"; head -n 20 "$work/out"; }
    exit 1
}
. "$here/tests/levels_project.sh"
levels_project "$here/example/demo" "$base"
# The longest name there can be a view of with all three settings, and something that uses it.
long=long_$(printf '%0235d' 0)
printf '// ccoup\n#include "demo/function_%s.h"\nint %s(void) { return 1; }\n' $long $long > "$base/src/demo/function_$long.c"
printf '// ccoup\n#pragma once\nint %s(void);\n' $long > "$base/include/demo/function_$long.h"
printf '// ccoup\n#include "demo/function_%s.h"\nstatic int long_user(void) { return %s(); }\n' $long $long > "$base/src/demo/function_long_user.h"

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
start() { # a new copy, mounted unless this is the round without a mount
    fresh
    [ $mode = none ] || mount_it
}
dirs() { for kv in $1; do printf '%s/' "$kv"; done; }
options() { for kv in $1; do printf ' --%s' "$kv"; done; }
file_of() { case $1 in src) echo src.c ;; *) echo "$1/$2.c" ;; esac; }
id() { sed -n '1s/^.. ccoup view \([0-9a-f]\{8\}\): .*/\1/p' "$1"; }
body() { tail -n +2 "$1"; }
first() { head -n 1 "$1" | sed 's/^.. ccoup view [0-9a-f]\{8\}: //'; } # without the id
get() { # get <settings> <query>...: the view, in v.c
    gs=$1
    shift
    if [ $mode = write ]; then
        vpath=$m/query/$(dirs "$gs")$(file_of "$@")
        cat "$vpath" > "$work/v.c" 2> "$work/err" || fail "read $vpath"
    else
        "$c" query "$p" "$@" $(options "$gs") > "$work/v.c" 2> "$work/err" || fail "query $* $(options "$gs")"
    fi
}
edit() { sed -i "$1" "${2:-$work/v.c}"; }
cut_block() { edit "/^\/\/ ccoup $1\$/,/^\$/d"; } # its marker, its text, and the empty line after it
append() { printf '\n%s\n' "$1" >> "$work/v.c"; }
keep() { rm -rf "$work/before"; mkdir "$work/before"; cp -r "$p/src" "$p/include" "$work/before"; }
same() { # same <what>: the project is as keep() found it
    for d in src include; do
        diff -r "$work/before/$d" "$p/$d" > "$work/diff" || { cat "$work/diff"; fail "$1: files changed"; }
    done
}
changes() { # what is different since keep()
    { (cd "$work/before" && find src include -type f); (cd "$p" && find src include -type f); } | sort -u |
        while read -r f; do
            if [ ! -e "$work/before/$f" ]; then echo "new $f"
            elif [ ! -e "$p/$f" ]; then echo "deleted $f"
            elif ! cmp -s "$work/before/$f" "$p/$f"; then echo "changed $f"
            fi
        done
}
put() { # save v.c in the way of this round
    keep
    status=0
    : > "$work/out"; : > "$work/err"
    if [ $mode = write ]; then
        ( cat "$work/v.c" > "$vpath" ) 2> /dev/null || status=1
        [ $status -eq 0 ] || cat "$m/query/failed/$(id "$work/v.c")/reason" > "$work/err" 2>/dev/null || :
    else
        timeout 60 "$c" save "$p" "$work/v.c" > "$work/out" 2> "$work/err" < /dev/null || status=$?
    fi
}
saved() { # saved <what> <changes>: exactly these, in the files
    [ $status -eq 0 ] || fail "$1: not saved"
    printf '%s\n' "${2:-}" | sed '/^$/d' | sort > "$work/a"
    changes | sort | diff -u "$work/a" - || fail "$1: other changes"
}
includes_only() { # includes_only <what> <file>...: these changed in #include lines at most
    what=$1
    shift
    for f; do
        [ -e "$p/$f" ] || fail "$what: $f is gone"
        grep -v '^#include ' "$work/before/$f" > "$work/a"
        grep -v '^#include ' "$p/$f" | diff -u "$work/a" - || fail "$what: $f changed"
    done
}
refused() { # refused <what> [<pattern in the reason>]
    [ $status -ne 0 ] || fail "$1: saved"
    [ $mode = write ] || [ $status -eq 1 ] || fail "$1: status $status"
    [ -s "$work/err" ] || fail "$1: no reason"
    grep -qi -- "${2:-.}" "$work/err" || fail "$1: wrong reason, not: ${2:-}"
    same "$1"
}
e_body() { edit 's/vec_pushes++/vec_pushes += 1/'; }
e_pop() { append '// ccoup demo function vec_pop
int vec_pop(struct vec *v)
{
    return v->data[--v->len];
}'; }
pop_files='new include/demo/function_vec_pop.h
new src/demo/function_vec_pop.c'

for mode in write mount none; do
    # 10. A full block is saved, and the others stay as they are, or are left out.
    start
    get users=signature depends_on vec_push
    grep -qx '// ccoup demo function main signature' "$work/v.c" || fail "the test needs main at level signature"
    e_body
    put; saved "full target changed" 'changed src/demo/function_vec_push.c'
    start
    get users=signature depends_on vec_push
    e_body
    cut_block 'demo function main signature'; cut_block 'demo function vec_fill signature'
    cut_block 'unmanaged function um.c:6-um.c:6 signature'
    grep -q '^// ccoup .* signature$' "$work/v.c" && fail "the test leaves out the blocks at level signature"
    put; saved "full target changed, the others left out" 'changed src/demo/function_vec_push.c'
    start
    get 'uses=marker' with_dep vec_push
    e_body; put; saved "uses at level marker" 'changed src/demo/function_vec_push.c'
    get 'uses=marker' with_dep vec_push
    edit 's/vec_pushes += 1/vec_pushes += 2/'
    cut_block 'demo struct vec marker'; cut_block 'demo global vec_pushes marker'
    put; saved "uses at level marker left out" 'changed src/demo/function_vec_push.c'
    get 'targets=signature users=marker' with_dep vec_push
    grep -q ': 4;' "$work/v.c" || fail "the test needs vec_grow in full"
    edit 's/: 4;/: 8;/'
    put; saved "a use in full next to other levels" 'changed src/demo/function_vec_grow.h'
    # Only depends_on views delete what is missing. (vec_bad is in a with_dep view of vec.)
    get 'targets=full users=signature' src
    cut_block 'demo function vec_grow'; cut_block 'demo function main'; cut_block 'demo function vec_push'
    put; saved "src.c with blocks left out"
    get 'uses=signature' with_dep vec_push
    cut_block 'demo function vec_push'
    put; saved "with_dep without its target"
    get 'targets=full uses=marker' with_dep vec_bad
    cut_block 'demo function vec_bad'
    put; saved "with_dep without its target, which has an error"
    get 'targets=full' prefix vec_
    cut_block 'demo function vec_push'
    put; saved "prefix without a block"

    # 11. What is not full is not changed, and a level is only given by a view.
    refuse() { # refuse <what> <settings> <query> <command that edits v.c> [<pattern in the reason>]
        start
        get "$2" $3
        e_body # with a change that could be saved, which is not saved either
        cp "$work/v.c" "$work/a"
        eval "$4"
        cmp -s "$work/a" "$work/v.c" && fail "$1: the test changes nothing"
        put; refused "$1" "${5:-}"
    }
    refuse "signature changed" users=signature 'depends_on vec_push' "edit 's/^int main(void);$/int main(int argc);/'"
    refuse "comment changed" users=signature 'depends_on vec_push' "edit 's,^/\* The program. \*/$,/* The app. */,'"
    refuse "unmanaged signature changed" users=signature 'depends_on vec_push' "edit 's/^void um_old(struct vec \*v);$/void um_old(struct vec *w);/'"
    refuse "text below a marker" uses=marker 'with_dep vec_push' "edit 's/^\(.. ccoup demo global vec_pushes marker\)$/\1\nint vec_pushes = 1;/'"
    refuse "text left out below a marker" users=signature 'depends_on vec_push' "edit '/^int main(void);$/d'"
    refuse "signature to marker" users=signature 'depends_on vec_push' "edit 's/^\(.. ccoup demo function main\) signature$/\1 marker/; /^int main(void);$/d; /^.. The program. .\/$/d'"
    refuse "signature to full" users=signature 'depends_on vec_push' "edit 's/^\(.. ccoup demo function main\) signature$/\1/'"
    refuse "marker to signature" uses=marker 'with_dep vec_push' "edit 's,^\(.. ccoup demo struct vec\) marker$,\1 signature\n/* A vector. */\nstruct vec;,'"
    refuse "marker to full" uses=marker 'with_dep vec_push' "edit 's/^\(.. ccoup demo global vec_pushes\) marker$/\1\nint vec_pushes;/'"
    refuse "a full block given level signature" users=signature 'depends_on vec_push' "edit 's/^\(.. ccoup demo function vec_push\)$/\1 signature/'"
    refuse "a full block given level marker" users=signature 'depends_on vec_push' "edit 's/^\(.. ccoup demo function vec_push\)$/\1 marker/'"
    refuse "a full block given a level in a view without settings" '' 'depends_on vec_push' "edit 's/^\(.. ccoup demo function main\)$/\1 signature/'"
    refuse "a full unmanaged block given a level" uses=signature 'depends_on vec_push' "edit 's/^\(.. ccoup unmanaged function um.c:6-um.c:6\)$/\1 signature/'"
    for level in signature marker; do
        refuse "a new block at level $level" users=signature 'depends_on vec_push' \
            "append '// ccoup demo function vec_pop $level
int vec_pop(struct vec *v);'"
        refuse "a new block in full code at level $level" '' 'prefix vec_' \
            "append '// ccoup demo function vec_pop $level
int vec_pop(struct vec *v) { return 0; }'"
    done
    refuse "a new block with a level and no text" '' 'prefix vec_' "append '// ccoup demo function vec_pop marker'"
    # A function called signature.
    start
    get users=signature depends_on start_level
    grep -qx '// ccoup demo function signature signature' "$work/v.c" || fail "the test needs signature at level signature"
    edit 's/start_level = 3;/start_level = 4;/'
    put; saved "next to a function called signature" 'changed src/demo/global_start_level.c'
    get '' depends_on signature
    edit 's/return start_level;/return start_level + 1;/'
    put; saved "a function called signature" 'changed src/demo/function_signature.c'
    get targets=signature depends_on signature
    grep -qx '// ccoup demo function signature signature' "$work/v.c" || fail "the test needs signature at level signature"
    put; saved "a function called signature at level signature"
    get targets=marker prefix signature
    grep -qx '// ccoup demo function signature marker' "$work/v.c" || fail "the test needs signature at level marker"
    put; saved "a function called signature at level marker"
    cut_block 'demo function signature marker'; put; saved "a function called signature left out"

    # 12. A target that is not full is never deleted, nor taken for a new block.
    for level in signature marker; do
        start
        get targets=$level depends_on vec_push
        grep -qx "// ccoup demo function vec_push $level" "$work/v.c" || fail "the test needs vec_push at level $level"
        put; saved "target at level $level as it is"
        cut_block "demo function vec_push $level"
        put; saved "target at level $level left out"
        get targets=$level depends_on vec_push
        cut_block "demo function vec_push $level"; e_pop
        put; saved "target at level $level left out, and a new function" "$pop_files"
        get targets=$level depends_on MODE_A
        cut_block "demo enum mode $level"
        put; saved "enum at level $level left out"
        # Unmanaged.
        get targets=$level depends_on um_old
        grep -qx "// ccoup unmanaged function um.c:6-um.c:6 $level" "$work/v.c" || fail "the test needs um_old at level $level"
        put; saved "unmanaged target at level $level as it is"
        cut_block "unmanaged function um.c:6-um.c:6 $level"
        put; saved "unmanaged target at level $level left out"
        get targets=$level depends_on um_old
        cut_block "unmanaged function um.c:6-um.c:6 $level"
        append '// ccoup demo function um_new
int um_new(void) { return 2; }'
        put; saved "unmanaged target at level $level left out, and a new function" 'new include/demo/function_um_new.h
new src/demo/function_um_new.c'
    done
    start
    get '' depends_on MODE_A
    cut_block 'demo enum mode'
    put; saved "enum left out, as before"
    # A user that is left out is not moved to a new block of the same name elsewhere.
    for what in 'lib_1 function vec_fill|void vec_fill(struct vec *v) { v->len = 0; }|demo function vec_fill' \
        'demo function um_old|void um_old(struct vec *v) { v->len = 1; }|unmanaged function um.c:6-um.c:6'; do
        start
        new=${what%%|*} old=${what##*|} text=${what#*|}
        text=${text%|*}
        get users=signature depends_on vec_push
        cut_block "$old signature"
        append "// ccoup $new
$text"
        put
        case $old in
        demo*) includes_only "$old left out and $new added" src/demo/function_vec_fill.c include/demo/function_vec_fill.h ;;
        *) cmp "$work/before/src/unmanaged/um.c" "$p/src/unmanaged/um.c" || fail "$old left out and $new added: um.c changed" ;;
        esac
        changes | grep '^deleted ' && fail "$old left out and $new added: deleted"
        [ $status -ne 0 ] || [ -n "$(changes)" ] || fail "$old left out and $new added: $new not saved"
    done

    # 13. A full target is still deleted when it is left out, and renamed.
    start
    get users=signature depends_on vec_push; cp "$work/v.c" "$work/one"
    cut_block 'demo function vec_push'
    put; [ $status -eq 0 ] || fail "full target left out: not saved"
    [ "$(changes | grep -v '^changed ' | tr '\n' ' ')" = 'deleted include/demo/function_vec_push.h deleted src/demo/function_vec_push.c ' ] ||
        fail "full target left out: $(changes)"
    includes_only "full target left out" src/demo/function_main.c src/demo/function_vec_fill.c src/unmanaged/um.c
    for e in 's/^void vec_push(/void vec_add(/' 's/\bvec_push\b/vec_add/g'; do
        start
        get users=signature depends_on vec_push
        edit "$e"
        put
        [ $status -eq 0 ] || fail "rename with $e: not saved"
        [ -f "$p/src/demo/function_vec_add.c" ] && [ -f "$p/include/demo/function_vec_add.h" ] || fail "rename with $e: not renamed"
        [ ! -e "$p/src/demo/function_vec_push.c" ] && [ ! -e "$p/include/demo/function_vec_push.h" ] || fail "rename with $e: old files left"
        includes_only "rename with $e" src/demo/function_main.c src/demo/function_vec_fill.c src/unmanaged/um.c
        grep -q 'vec_push(&v, i)' "$p/src/demo/function_main.c" || fail "rename with $e: a user that is not shown was renamed"
    done
    # A name in a signature cannot be replaced there.
    start
    get users=signature depends_on mode_t2
    grep -qx 'mode_t2 get_mode(void);' "$work/v.c" || fail "the test needs mode_t2 in a signature"
    edit 's/\bmode_t2\b/mode_t3/g'
    put; refused "rename of a name in a signature" 'users=full'

    # 11. Also not when the text of the target brings it back.
    if [ $mode != none ]; then
        start
        get users=signature depends_on vec_push; cp "$work/v.c" "$work/one"
        cut_block 'demo function vec_push'
        put; [ $status -eq 0 ] || fail "remove"
        cp "$work/one" "$work/v.c"
        edit 's/^int main(void);$/int main(int argc);/'
        put; refused "a change in a signature where a target comes back"
        [ ! -e "$p/src/demo/function_vec_push.c" ] || fail "the target came back"
        cp "$work/one" "$work/v.c"
        put; [ $status -eq 0 ] || fail "bring back: not saved"
        [ -f "$p/src/demo/function_vec_push.c" ] || fail "bring back: not there"
    fi
done

# --- 14. After a refused save, current.c has the same settings and levels.

mode=write
current() { # current <what> <settings> <query>...: current.c of v.c is that view as it is now
    what=$1 s=$2
    shift 2
    f=$m/query/failed/$(id "$work/v.c")/current.c
    [ -f "$f" ] || fail "$what: no current.c"
    rm -f "$work/current"; cat "$f" > "$work/current"
    cp "$work/v.c" "$work/mine"
    get "$s" "$@"
    [ "$(first "$work/current")" = "$(first "$work/v.c")" ] || fail "$what: first line of current.c: $(head -n 1 "$work/current")"
    body "$work/v.c" > "$work/a"
    body "$work/current" | diff -u "$work/a" - || fail "$what: current.c is not the view"
    cp "$work/mine" "$work/v.c"
}
for a in "users=signature|depends_on vec_push|depends_on vec_push; users=signature (4 declarations)|s/^int main(void);\$/int main(int x);/" \
    "targets=signature users=signature uses=signature|depends_on $long|depends_on $long; targets=signature; users=signature; uses=signature (2 declarations)|s/^static int long_user(void);\$/static int long_user(int x);/" \
    "uses=signature users=signature targets=signature|depends_on $long|depends_on $long; targets=signature; users=signature; uses=signature (2 declarations)|s/^int $long(void);\$/int $long(int x);/"; do
    s=${a%%|*} rest=${a#*|}
    qy=${rest%%|*} rest=${rest#*|}
    want=${rest%%|*} script=${rest#*|}
    start
    get "$s" $qy
    [ "$(first "$work/v.c")" = "$want" ] || fail "first line: $(head -n 1 "$work/v.c")"
    cp "$work/v.c" "$work/one"
    # Refused for what it changes.
    edit "$script"
    cmp -s "$work/one" "$work/v.c" && fail "the test changes nothing"
    put; refused "$qy: signature changed"
    current "$qy: signature changed" "$s" $qy
    # Stale.
    cp "$work/one" "$work/v.c"
    edit 's/return 1;/return 2;/' "$p/src/demo/function_$long.c"; edit 's/vec_pushes++;/vec_pushes += 2;/' "$p/src/demo/function_vec_push.c"
    put; refused "$qy: stale"
    current "$qy: stale" "$s" $qy
    # Forgotten.
    get "$s" $qy; cp "$work/v.c" "$work/one"
    k=0
    while [ $k -lt 520 ]; do head -c 1 "$m/query/prefix/nothing.c" > /dev/null; k=$((k + 1)); done
    put; refused "$qy: forgotten"
    current "$qy: forgotten" "$s" $qy
    # Read before mounting again.
    get "$s" $qy
    unmount; mount_it
    vpath=$m/query/$(dirs "$s")$(file_of $qy)
    put; refused "$qy: before mounting again"
    current "$qy: before mounting again" "$s" $qy
done

# --- Only without a mount.

mode=none
# 18. Renaming everywhere, with the settings in the first line.
start
get users=signature depends_on vec_push
edit 's/\bvec_push\b/vec_add/g'
head -n 1 "$work/v.c" | grep -q ': depends_on vec_add; users=signature (' || fail "the test needs the name replaced in the first line"
put; [ $status -eq 0 ] || fail "rename everywhere: not saved"
[ -f "$p/src/demo/function_vec_add.c" ] && [ ! -e "$p/src/demo/function_vec_push.c" ] || fail "rename everywhere: not renamed"

# 19. The settings are part of the content id.
start
get '' depends_on vec_push; cp "$work/v.c" "$work/plain"
get uses=marker depends_on vec_push; cp "$work/v.c" "$work/uses"
get users=signature depends_on vec_push; cp "$work/v.c" "$work/users"
body "$work/plain" > "$work/a"; body "$work/uses" | diff -u "$work/a" - || fail "the test needs uses=marker to change nothing"
[ "$(id "$work/plain")" != "$(id "$work/uses")" ] || fail "the same id with uses=marker"
[ "$(id "$work/plain")" != "$(id "$work/users")" ] && [ "$(id "$work/uses")" != "$(id "$work/users")" ] ||
    fail "the same id with users=signature"
get users=full depends_on vec_push
e_body; put; saved "a view with a setting at its default" 'changed src/demo/function_vec_push.c'
# Settings changed in the first line make the view stale.
for e in 's/; users=signature (/; users=marker (/' 's/; users=signature (/ (/' 's/; users=signature (/; users=signature; uses=marker (/'; do
    start
    get users=signature depends_on vec_push
    e_body; edit "1$e"
    put; refused "first line changed with $e" 'changed'
done
# Settings that do not exist.
for a in 'colour=full|colour' 'users=big|big' 'users=|users' 'users=signature; users=signature|users' \
    'users=signature; users=marker|users' 'detail=marker; detail=marker|detail'; do
    start
    get users=signature depends_on vec_push
    e_body; edit "1s/; users=signature (/; ${a%|*} (/"
    put; refused "first line with $a" "${a#*|}"
done
# A rename of a name that is also a value.
start
get users=signature depends_on signature
head -n 1 "$work/v.c" | grep -q ': depends_on signature; users=signature (' || fail "the test needs that first line"
edit 's/\bsignature\b/sig2/g'
put; refused "rename of signature" 'setting'
grep -q 'sig2' "$work/err" || fail "rename of signature: the setting is not named"
[ ! -s "$work/out" ] || fail "rename of signature: a view is printed"

# 20. The view that a refused save prints has the settings.
printed() { # printed <what> <settings> <query>...: out is that view as it is now
    what=$1 s=$2
    shift 2
    rm -f "$work/current"; cp "$work/out" "$work/current"
    "$c" query "$p" "$@" $(options "$s") > "$work/now" || fail "$what: query"
    [ "$(first "$work/current")" = "$(first "$work/now")" ] || fail "$what: first line: $(head -n 1 "$work/current")"
    body "$work/now" > "$work/a"
    body "$work/current" | diff -u "$work/a" - || fail "$what: not the view as it is now"
}
for mode in none mount; do
    start
    get 'users=signature uses=marker' related_to vec_push
    edit 's/vec_push(v, 1)/vec_push(v, 2)/' "$p/src/demo/function_vec_fill.c"
    e_body; put; refused "stale" 'changed'
    printed "stale" 'users=signature uses=marker' related_to vec_push
    first "$work/current" | grep -q '^related_to vec_push; users=signature; uses=marker (7 declarations)' ||
        fail "stale: first line: $(head -n 1 "$work/current")"
    if [ $mode = none ]; then
        cmp "$work/current" "$work/now" || fail "stale: not what query prints"
    else
        head -n 1 "$work/current" | grep -q 'not mounted' && fail "stale: not a view of the mount"
    fi
    cp "$work/current" "$work/v.c"; e_body
    put; saved "the view printed" 'changed src/demo/function_vec_push.c'
done
mode=mount
fresh
get 'targets=signature users=marker' depends_on vec_push
mount_it
e_body; put; refused "printed before mounting"
printed "printed before mounting" 'targets=signature users=marker' depends_on vec_push
first "$work/current" | grep -q '^depends_on vec_push; targets=signature; users=marker (4 declarations)$' ||
    fail "printed before mounting: first line: $(head -n 1 "$work/current")"
grep -qx '// ccoup demo function main marker' "$work/current" || fail "printed before mounting: levels"
unmount
echo "levels_save: all tests passed"
