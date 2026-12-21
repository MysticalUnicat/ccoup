#!/bin/sh
# Checks that options can be anywhere after the name of a command.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
p=$work/demo m=$work/mnt c=$here/ccoup
trap 'fusermount3 -u "$m" 2>/dev/null || :; rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; cat "$work/err" 2>/dev/null; exit 1; }
cp -r "$here/example/demo" "$work/base"
rm -f "$work/base/demo"
mkdir "$m"
cat > "$work/base/src/unmanaged/level.c" <<'X'
#ifdef EXTRA
int extra(void) { return 1; }
#endif
int level = EXTRA;
X
echo 'int get_level(void) { return EXTRA; }' > "$work/base/src/demo/function_get_level.c"
echo 'int get_level(void);' > "$work/base/include/demo/function_get_level.h"

# Every run starts with a new copy, so without .ccoup-cache.db, which would remember
# the options of the last one.
run() { # run <word>...
    rm -rf "$p"; cp -r "$work/base" "$p"
    status=0
    timeout 60 "$c" "$@" > "$work/out" 2> "$work/err" || status=$?
}
state() { (cd "$p" && find . -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort); }
run_at() { # run_at <position> <option> <command> <word>...: before that word, from 0
    at=$1 option=$2 command=$3
    shift 3
    n=0 count=$#
    for word; do
        [ $n -ne "$at" ] || set -- "$@" "$option"
        set -- "$@" "$word"
        n=$((n + 1))
    done
    [ "$at" -lt "$count" ] || set -- "$@" "$option"
    shift "$count"
    line="$command $*"
    run "$command" "$@"
}
anywhere() { # anywhere <text in the output> <command> <word>...
    want=$1
    shift
    run "$@" -DEXTRA=3
    [ $status -eq 0 ] || fail "$*: status $status"
    grep -qF -- "$want" "$work/out" || fail "$*: no $want"
    cp "$work/out" "$work/out1"; cp "$work/err" "$work/err1"; state > "$work/state1"
    at=0
    while [ $at -lt $# ]; do
        run_at $at -DEXTRA=3 "$@"
        [ $status -eq 0 ] || fail "$line: status $status"
        diff -u "$work/out1" "$work/out" || fail "$line: other output"
        diff -u "$work/err1" "$work/err" || fail "$line: other messages"
        state | diff -u "$work/state1" - || fail "$line: other files"
        at=$((at + 1))
    done
}
named() { sed "s,$here,,g; s,$work,,g" "$work/err" | grep -q colour || fail "$*: colour is not named"; }
refused() { # refused <command line>...: status 2, and nothing else
    [ $status -eq 2 ] || fail "$*: status $status"
    [ ! -s "$work/out" ] || fail "$*: there is output"
    [ -s "$work/err" ] || fail "$*: no message"
    diff -r "$work/base" "$p" || fail "$*: files changed"
}

# The same wherever it is. Where it can be seen, the option has its effect.
without() { # without <text> <command> <word>...
    text=$1
    shift
    run "$@"
    grep -qF -- "$text" "$work/out" && fail "$*: $text without the option"
    :
}
for a in 'int extra(void)|query prefix extra' 'function extra|decls src/unmanaged/level.c' \
    'macro EXTRA <command-line>|deps src/unmanaged/level.c' 'global level|promote'; do
    text=${a%%|*} words=${a#*|}
    command=${words%% *} rest=${words#"$command"}
    without "$text" "$command" "$p" $rest
    anywhere "$text" "$command" "$p" $rest
done
anywhere 'function vec_push' query "$p" depends_on vec_push
anywhere 'function vec_push' query "$p" module demo
anywhere 'function vec_push' query "$p" src
run includes "$p" src/demo/function_get_level.c
[ $status -ne 0 ] || fail "EXTRA is known without the option"
anywhere '"demo/function_get_level.h"' includes "$p" src/demo/function_get_level.c
run promote "$p" global level
[ $status -ne 0 ] || fail "level promoted without the option"
anywhere 'changed src/unmanaged/level.c' promote "$p" global level
anywhere 'changed src/unmanaged/level.c' promote "$p" global level demo
[ -f "$p/src/demo/global_level.c" ] || fail "level is not in demo"
run query "$p" prefix extra -DEXTRA=3
sed 's/return 1/return 2/' "$work/out" > "$work/extra.c"
run save "$p" "$work/extra.c"
[ $status -eq 1 ] || fail "extra saved without the option"
anywhere 'changed src/unmanaged/level.c' save "$p" "$work/extra.c"

# Several, in different places.
run query -DOTHER "$p" prefix -DEXTRA=3 extra -DLAST
[ $status -eq 0 ] && grep -q 'int extra(void)' "$work/out" || fail "several options"

# Any other option is refused, wherever it is.
unknown() { # unknown <option> <command> <word>...
    option=$1
    shift
    at=0
    while [ $at -lt $# ]; do
        run_at $at "$option" "$@"
        refused "$line"
        at=$((at + 1))
    done
}
for o in --users=full --colour=full --users -x -D -; do
    case $o in
    --users=full) ;; # a setting of query
    *) unknown $o query "$p" depends_on vec_push
       unknown $o query "$p" src ;;
    esac
    unknown $o decls "$p" src/unmanaged/hello.c
    unknown $o deps "$p" src/unmanaged/hello.c
    unknown $o includes "$p" src/demo/function_main.c
    unknown $o promote "$p"
    unknown $o save "$p"
    unknown $o save "$p" "$work/extra.c"
    unknown $o promote "$p" function say_hello
    unknown $o promote "$p" function say_hello demo
done
for words in 'depends_on vec_push' src; do # a setting is named
    for at in 0 1 2 3; do
        run_at $at --colour=full query "$p" $words
        refused "$line"
        named "$line"
    done
done
run query "$p" -DEXTRA --colour=full depends_on vec_push
refused "a setting after -D"; named "a setting after -D"

# Too few or too many words; options do not count.
for words in query "query $p" "query $p depends_on" "query $p depends_on vec_push x" "query $p src x" \
    decls "decls $p" "decls $p src/unmanaged/hello.c x" deps "deps $p" "deps $p src/unmanaged/hello.c x" \
    includes "includes $p" "includes $p src/demo/function_main.c x" \
    save "save $p $work/extra.c x" "save $p $work/missing.c" \
    promote "promote $p function" "promote $p function say_hello demo x"; do
    run $words; refused "$words"
    run $words -DEXTRA; refused "$words -DEXTRA"
    run ${words%% *} -DEXTRA ${words#"${words%% *}"}; refused "$words, with -DEXTRA first"
done

# Names that start with "-".
run query "$p" src
mv "$p" "$work/-demo"
echo 'int dash;' > "$work/-demo/-dash.c"
(cd "$work" && "$c" query -DEXTRA ./-demo prefix vec) | grep -q 'function vec_push' || fail "./-demo"
(cd "$work" && "$c" decls ./-demo -DEXTRA ./-dash.c) | grep -q 'global dash' || fail "./-dash.c"
rm -r "$work/-demo"

# Mounting still passes what it does not know to FUSE.
run query "$p" src
"$c" "$p" "$m" -o fsname=ccoup_options -DEXTRA=3 -o noatime || fail "mount"
grep -q "^ccoup_options $m " /proc/mounts || fail "the options of FUSE"
grep -q 'int extra(void)' "$m/query/prefix/extra.c" || fail "-D of the mount"
fusermount3 -u "$m"
"$c" "$p" "$m" --users=full 2> "$work/err" && fail "mounted with an unknown option"
grep -q 'fuse: unknown option' "$work/err" || fail "not given to FUSE"
"$c" new "$work/made" "$m" -DEXTRA=3 -o fsname=ccoup_options || fail "new"
grep -q "^ccoup_options $m " /proc/mounts || fail "the options of FUSE with new"
[ -f "$work/made/Makefile" ] || fail "new made nothing"
fusermount3 -u "$m"
echo "options: all tests passed"
