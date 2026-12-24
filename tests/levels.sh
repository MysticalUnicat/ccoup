#!/bin/sh
# Checks the settings of views (targets, uses, users and detail), and the level that they
# give each block: in the mount, with `ccoup query` in it, and with `ccoup query` without it.
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
c=$here/ccoup p=$work/demo m=$work/mnt mounted= mode=none
clean_up() {
    if [ -n "$mounted" ]; then
        fusermount3 -u "$m" 2>/dev/null || { pkill -KILL -f "^$c $p $m"; fusermount3 -uz "$m" 2>/dev/null; } || :
    fi
    rm -rf --one-file-system "$work"
}
trap clean_up EXIT
trap 'exit 1' HUP INT TERM
fail() {
    echo "FAIL ($mode): $*"
    [ ! -s "$work/err" ] || { echo "stderr:"; head -n 20 "$work/err"; }
    exit 1
}
. "$here/tests/levels_project.sh"
levels_project "$here/example/demo" "$p"
mkdir "$m"

# What level signature shows of each declaration in the project.
sig() { # sig <marker without a level>
    case $1 in
    'demo struct vec') printf '/* A vector. */\nstruct vec;\n' ;;
    'demo struct item') echo 'struct item;' ;;
    'demo enum mode') printf '/* Modes. */\nenum mode { MODE_A, MODE_B };\n' ;;
    'demo typedef mode_t2') printf '/* A mode. */\ntypedef enum mode mode_t2;\n' ;;
    'demo function vec_bad') echo 'static int vec_bad(struct vec *v);' ;; # the error is in the body
    'demo function vec_bad2') echo 'static int vec_bad2(struct vec *v, ) { return v->len; }' ;; # it is not
    'demo function vec_grow') echo 'static void vec_grow(struct vec *v);' ;;
    'demo global start_level') printf '/* Where it starts. */\nextern int start_level;\n' ;;
    'demo global vec_pushes') printf '/* Counts pushes. */\nextern int vec_pushes;\n' ;;
    'demo function get_mode') echo 'mode_t2 get_mode(void);' ;;
    'demo function item') echo 'int item(struct item *it);' ;;
    'demo function main') printf '/* The program. */\nint main(void);\n' ;;
    'demo function ping') echo 'int ping(int n);' ;;
    'demo function pong') echo 'int pong(int n);' ;;
    'demo function signature') echo 'int signature(void);' ;;
    'demo function vec_fill') echo 'void vec_fill(struct vec *v);' ;;
    'demo function vec_push') printf '/* Adds one. */\nvoid vec_push(struct vec *v, int x);\n' ;;
    'lib_1 function one') echo 'int one(void);' ;;
    'unmanaged struct u.c:2-u.c:2') echo 'struct ust;' ;;
    'unmanaged typedef u.c:3-u.c:3') echo 'typedef struct ust ust_t;' ;;
    'unmanaged global u.c:4-u.c:4') echo 'static int ug;' ;;
    'unmanaged union u.c:5-u.c:5') echo 'union uu;' ;;
    'unmanaged enum u.c:6-u.c:6') echo 'enum ue { UE_A, UE_B };' ;;
    'unmanaged function u.c:8-u.c:8') echo 'int urec(int n);' ;; # no comment, as in full
    'unmanaged global u.c:9-u.c:9') echo 'int uv = 5, uw;' ;; # two declarations
    'unmanaged function u.c:10-u.c:10') echo 'static int uhelp(int x);' ;;
    'unmanaged function u.c:11-u.c:11') echo 'int utwice(int x);' ;;
    'unmanaged global u.c:12-u.c:12') echo 'extern int uval;' ;;
    'unmanaged struct u2.c:1-u2.c:1' | 'unmanaged typedef u2.c:1-u2.c:1') echo 'typedef struct utw { int b; } utw_t;' ;;
    'unmanaged function u2.c:2-u2.c:2') echo 'int utw(utw_t *t);' ;;
    'unmanaged struct u2.c:3-u2.c:3') echo 'typedef struct uq { int c; } uq_t;' ;;
    'unmanaged function um.c:4-um.c:4') echo 'void um(struct vec *v);' ;;
    'unmanaged function um.c:6-um.c:6') echo 'void um_old(struct vec *v);' ;;
    'unmanaged function hello.c:3-hello.c:3') echo 'void say_hello(void);' ;;
    *) fail "the test does not know the signature of $1" ;;
    esac
}

# A view as "@@ <marker>" lines, each followed by the text of its block.
dump() { # dump <view>
    awk 'function flush() { while (n > 0 && text[n] == "") n--; for (k = 1; k <= n; k++) print text[k]; n = 0 }
        NR == 1 { next }
        /^\/\/ ccoup / && !/^\/\/ ccoup (error|unparsed) / { flush(); print "@@ " $0; next }
        { text[++n] = $0 }
        END { flush() }' "$1"
}
no_id() { sed '1s/^\(.. ccoup view \)[0-9a-f]\{8\}:/\1XXXXXXXX:/' "$1"; }
body() { tail -n +2 "$1"; }
first() { head -n 1 "$1" | sed 's/^.. ccoup view [0-9a-f]\{8\}: //'; } # without the id
dirs() { for kv in $1; do printf '%s/' "$kv"; done; }
options() { for kv in $1; do printf ' --%s' "$kv"; done; }
file_of() { case $1 in src) echo src.c ;; *) echo "$1/$2.c" ;; esac; }
view() { # view <file> <settings> <query>...: in the mount (mount), or with ccoup query (none, query)
    vf=$1 vs=$2
    shift 2
    case $mode in
    mount) cat "$m/query/$(dirs "$vs")$(file_of "$@")" > "$vf" 2> "$work/err" || fail "read $(dirs "$vs")$(file_of "$@")" ;;
    *) "$c" query "$p" "$@" $(options "$vs") > "$vf" 2> "$work/err" || fail "query $* $(options "$vs")" ;;
    esac
}

# The levels that settings give.
levels_of() { # levels_of <settings>: sets lt, lu and lr, for targets, uses and users
    lt=full lu=full lr=full ld= gu= gr=
    for kv in $1; do
        case $kv in
        targets=*) lt=${kv#*=} ;;
        uses=*) lu=${kv#*=} gu=1 ;;
        users=*) lr=${kv#*=} gr=1 ;;
        detail=*) ld=${kv#*=} ;;
        *) fail "the test has a wrong setting $kv" ;;
        esac
    done
    if [ -n "$ld" ]; then
        [ -n "$gu" ] || lu=$ld
        [ -n "$gr" ] || lr=$ld
    fi
}
first_settings() { # what the first line says about them, in key order
    for kv in targets=$lt users=$lr uses=$lu; do
        case $kv in *=full) ;; *) printf '; %s' "$kv" ;; esac
    done
}
up() { case $1/$level in full/* | signature/marker) level=$1 ;; esac; }
level_for() { # level_for <roles, like use,user>: sets level, the most detailed
    level=marker
    case ",$1," in *,target,*) up $lt ;; esac
    case ",$1," in *,use,*) up $lu ;; esac
    case ",$1," in *,user,*) up $lr ;; esac
}
block() { # block <marker> <level>: what the dump has of it
    if [ "$2" = full ]; then echo "@@ // ccoup $1"; else echo "@@ // ccoup $1 $2"; fi
    case $2 in
    full) awk -v b="@@ // ccoup $1" '$0 == b { on = 1; next } /^@@ / { on = 0 } on' "$work/plain.d" ;;
    signature) sig "$1" ;;
    esac
}

# check <settings> <query> <roles>: the view has each block at the level of its roles, and the
# same first line as without settings but for them. <roles> has a line "<roles>|<marker>"
# for each block, or is "*" if all are targets.
check() {
    cs=$1 qy=$2 roles=$3
    what="$cs: $qy"
    view "$work/plain.c" '' $qy
    view "$work/v.c" "$cs" $qy
    dump "$work/plain.c" > "$work/plain.d"
    dump "$work/v.c" > "$work/got.d"
    levels_of "$cs"
    sed -n 's/^@@ .. ccoup //p' "$work/plain.d" > "$work/markers"
    if [ "$roles" != '*' ]; then
        printf '%s\n' "$roles" | sed 's/^[^|]*|//' | sort > "$work/a"
        sort "$work/markers" | diff -u "$work/a" - || fail "$what: the test needs other declarations"
    fi
    : > "$work/want.d"
    while read -r base; do
        if [ "$roles" = '*' ]; then
            r=target
        else
            r=$(printf '%s\n' "$roles" | awk -F'|' -v b="$base" '$2 == b { print $1 }')
        fi
        level_for "$r"
        block "$base" $level >> "$work/want.d"
    done < "$work/markers"
    diff -u "$work/want.d" "$work/got.d" || fail "$what: not the right levels"
    n=$(sed -n '1s/.*(\([0-9]*\) declarations).*/\1/p' "$work/plain.c")
    want="$qy$(first_settings) ($n declarations)"
    got=$(first "$work/v.c")
    if [ $mode = none ]; then
        hash=${got##*, not mounted }
        [ "$got" = "$want, not mounted $hash" ] || fail "$what: first line: $got"
        [ "$hash" = "$(first "$work/plain.c" | sed 's/.*, not mounted //')" ] || fail "$what: the hash is not that of the query"
    else
        [ "$got" = "$want" ] || fail "$what: first line: $got"
    fi
}
same_view() { # same_view <what> <settings> <settings> <query>...: the same, apart from the id
    what=$1 s1=$2 s2=$3
    shift 3
    view "$work/a.c" "$s1" "$@"; view "$work/b.c" "$s2" "$@"
    no_id "$work/a.c" > "$work/a"; no_id "$work/b.c" > "$work/b"
    diff -u "$work/a" "$work/b" || fail "$what: \"$s1\" and \"$s2\" are not the same view"
    # Without a mount, the id is made from what the first line says, so it is the same too.
    [ $mode != none ] || cmp "$work/a.c" "$work/b.c" || fail "$what: \"$s1\" and \"$s2\" have other ids"
}

roles_with_dep='use|demo struct vec
use|demo function vec_grow
use|demo global vec_pushes
target|demo function vec_push'
roles_depends_on='user|demo function main
user|demo function vec_fill
target|demo function vec_push
user|unmanaged function um.c:6-um.c:6'
roles_related_to='use|demo struct vec
use|demo function vec_grow
use|demo global vec_pushes
user|demo function main
user|demo function vec_fill
target|demo function vec_push
user|unmanaged function um.c:6-um.c:6'

views() { # what is checked in each mode
    # 1. A depends_on view with users=signature.
    view "$work/plain.c" '' depends_on vec_push
    dump "$work/plain.c" > "$work/plain.d"
    { printf '@@ // ccoup demo function main signature\n/* The program. */\nint main(void);\n'
      printf '@@ // ccoup demo function vec_fill signature\nvoid vec_fill(struct vec *v);\n'
      block 'demo function vec_push' full
      printf '@@ // ccoup unmanaged function um.c:6-um.c:6 signature\nvoid um_old(struct vec *v);\n'
    } > "$work/want.d"
    grep -q 'vec_pushes++' "$work/want.d" || fail "the test needs vec_push in full"
    view "$work/v.c" users=signature depends_on vec_push
    dump "$work/v.c" | diff -u "$work/want.d" - || fail "depends_on with users=signature"
    first "$work/v.c" | grep -q '^depends_on vec_push; users=signature (4 declarations)' ||
        fail "first line of depends_on with users=signature: $(head -n 1 "$work/v.c")"
    check users=signature 'depends_on vec_push' "$roles_depends_on"

    # 2. Each setting changes its own role, and a setting for a role that a view does not
    # have changes nothing but the first line.
    for s in targets=signature targets=marker uses=signature uses=marker users=signature users=marker \
        'targets=marker uses=signature' 'targets=signature users=marker' 'users=signature uses=marker' \
        'targets=marker users=signature uses=marker' 'targets=signature users=marker uses=signature' \
        detail=signature 'targets=marker detail=signature' 'detail=marker users=signature' \
        'targets=full users=full uses=full'; do
        check "$s" 'with_dep vec_push' "$roles_with_dep"
        check "$s" 'depends_on vec_push' "$roles_depends_on"
        check "$s" 'related_to vec_push' "$roles_related_to"
    done
    # A block with two roles has the more detailed level: pong uses ping and is used by it,
    # and the function item is a target that uses the struct item.
    for s in 'uses=marker users=signature' 'uses=signature users=marker' 'uses=full users=marker' \
        'uses=marker users=full' 'targets=marker users=signature' 'targets=signature users=marker' \
        'targets=marker uses=signature' 'targets=marker uses=marker users=marker' detail=marker; do
        check "$s" 'related_to ping' 'target|demo function ping
use,user|demo function pong'
        check "$s" 'depends_on item' 'target|demo struct item
target,user|demo function item'
        check "$s" 'with_dep item' 'target,use|demo struct item
target|demo function item'
        check "$s" 'related_to item' 'target,use|demo struct item
target,user|demo function item'
    done
    # A use within a block gives no role.
    for s in targets=signature targets=marker 'targets=signature uses=full users=full' 'targets=marker detail=signature'; do
        check "$s" 'with_dep urec' 'use|unmanaged global u.c:4-u.c:4
target|unmanaged function u.c:8-u.c:8'
        check "$s" 'depends_on urec' 'target|unmanaged function u.c:8-u.c:8'
        check "$s" 'related_to urec' 'use|unmanaged global u.c:4-u.c:4
target|unmanaged function u.c:8-u.c:8'
    done
    view "$work/v.c" targets=signature with_dep urec
    grep -q 'urec(n - 1)' "$work/v.c" && fail "a recursive function is in full with targets=signature"
    # The struct and typedef on one line: utw_t is the target, the use of struct utw within the
    # line gives no role. With the function utw, which uses utw_t, the line is also a use.
    for s in targets=signature targets=marker 'targets=marker uses=signature' 'targets=signature users=marker' \
        'targets=marker detail=full' 'targets=signature detail=marker' 'uses=marker users=marker'; do
        check "$s" 'with_dep utw_t' 'target|unmanaged typedef u2.c:1-u2.c:1'
        check "$s" 'depends_on utw_t' 'target|unmanaged typedef u2.c:1-u2.c:1
user|unmanaged function u2.c:2-u2.c:2'
        check "$s" 'with_dep utw' 'target,use|unmanaged struct u2.c:1-u2.c:1
target|unmanaged function u2.c:2-u2.c:2'
    done
    # The name of a constant makes its enum a target.
    for s in targets=signature targets=marker 'targets=marker users=signature' users=marker; do
        check "$s" 'depends_on MODE_A' 'target|demo enum mode
user|demo typedef mode_t2
user|demo function get_mode'
        check "$s" 'depends_on um_old' 'target|unmanaged function um.c:6-um.c:6
user|unmanaged function um.c:4-um.c:4'
    done

    # 3, 4 and 5. Every block of prefix, module and src is a target. Signatures of every kind.
    for s in targets=signature targets=marker 'targets=signature detail=marker' 'users=signature uses=marker' \
        detail=marker; do
        check "$s" src '*'
        check "$s" 'module demo' '*'
        check "$s" 'module lib_1' '*'
        check "$s" 'prefix u' '*'
        check "$s" 'prefix vec_' '*'
    done
    for q in src 'module demo' 'prefix u' 'related_to vec_push'; do
        view "$work/v.c" 'targets=marker detail=marker' $q
        body "$work/v.c" | grep -v '^$' | grep -v '^// ccoup .* marker$' && fail "$q: more than markers with marker"
        view "$work/plain.c" '' $q
        [ "$(grep -c '^// ccoup ' "$work/v.c")" = "$(grep -c '^// ccoup ' "$work/plain.c")" ] || fail "$q: other markers with marker"
    done

    # 6. detail stands for uses and users.
    same_view "detail" detail=marker 'users=marker uses=marker' related_to vec_push
    first "$work/a.c" | grep -q '^related_to vec_push; users=marker; uses=marker (7 declarations)' ||
        fail "first line with detail=marker: $(head -n 1 "$work/a.c")"
    same_view "detail and users" 'detail=marker users=full' uses=marker related_to vec_push
    same_view "users and detail" 'users=full detail=marker' uses=marker related_to vec_push
    first "$work/a.c" | grep -q '^related_to vec_push; uses=marker (7 declarations)' ||
        fail "first line with detail=marker users=full: $(head -n 1 "$work/a.c")"
    same_view "detail and targets" 'detail=signature targets=marker' 'targets=marker users=signature uses=signature' \
        related_to vec_push

    # 7. Any order, and a default is not in the first line.
    same_view "order" 'users=signature uses=marker' 'uses=marker users=signature' related_to vec_push
    first "$work/a.c" | grep -q '^related_to vec_push; users=signature; uses=marker (7 declarations)' ||
        fail "first line with two settings: $(head -n 1 "$work/a.c")"
    same_view "order with targets" 'uses=marker targets=signature' 'targets=signature uses=marker' with_dep vec_push
    same_view "order in src" 'users=marker targets=signature' 'targets=signature users=marker' src
    same_view "a default" users=full '' related_to vec_push
    same_view "all defaults" 'uses=full targets=full detail=full users=full' '' related_to vec_push
    same_view "a default next to another" 'users=full uses=marker' uses=marker related_to vec_push
}

# --- Without a mount.

mode=none
views
# Options can be anywhere after the name of the command.
"$c" query "$p" related_to vec_push --users=signature --uses=marker > "$work/a.c" || fail "options at the end"
for words in "--uses=marker $p related_to vec_push --users=signature" "--users=signature --uses=marker $p related_to vec_push" \
    "$p --uses=marker related_to --users=signature vec_push" "$p related_to vec_push --uses=marker -DOTHER --users=signature"; do
    "$c" query $words > "$work/b.c" 2> "$work/err" || fail "query $words"
    case $words in
    *-DOTHER*) body "$work/a.c" > "$work/a"; body "$work/b.c" | diff -u "$work/a" - || fail "query $words" ;;
    *) cmp "$work/a.c" "$work/b.c" || fail "query $words" ;;
    esac
done
# Keep these, to compare them with the mount.
for a in 'targets=signature|module demo' 'targets=marker users=signature|src' 'users=signature|depends_on vec_push' \
    'detail=marker|related_to vec_push' 'uses=signature|with_dep vec_push' 'targets=signature|prefix u' \
    'targets=signature users=signature uses=signature|module lib_1'; do
    s=${a%%|*} qy=${a#*|}
    view "$work/none $s $qy.c" "$s" $qy
done

# 8. Settings that do not exist, and commands that have none.
state() { (cd "$p" && find . -type f ! -name '.ccoup-cache.db*' -exec cksum {} + | sort); }
state > "$work/state"
wrong() { # wrong <name in the message> <word>...
    named=$1
    shift
    status=0
    "$c" "$@" > "$work/out" 2> "$work/err" || status=$?
    [ $status -eq 2 ] || fail "$*: status $status"
    [ ! -s "$work/out" ] || fail "$*: there is output"
    [ -s "$work/err" ] || fail "$*: no message"
    [ -z "$named" ] || sed "s,$p,,g" "$work/err" | grep -q -- "$named" || fail "$*: $named is not named"
    state | diff -u "$work/state" - || fail "$*: files changed"
}
for q in 'depends_on vec_push' src 'module demo' 'prefix vec_'; do
    wrong colour query "$p" $q --colour=full
    wrong colour query "$p" $q --colour=signature --users=signature
    wrong users query "$p" $q --users=big
    wrong users query "$p" $q --users=
    wrong users query "$p" $q --users=Signature
    wrong users query "$p" $q --users=full --users=full
    wrong users query "$p" $q --users=signature --uses=marker --users=marker
    wrong detail query "$p" $q --detail=marker --detail=signature
    wrong targets query "$p" $q --targets=signature --targets=signature
done
for o in --users=signature --targets=full --detail=marker --uses=marker; do
    wrong '' decls "$p" src/unmanaged/hello.c $o
    wrong '' deps "$p" src/unmanaged/hello.c $o
    wrong '' includes "$p" src/demo/function_main.c $o
    wrong '' promote "$p" $o
    wrong '' promote "$p" function say_hello $o
    "$c" query "$p" depends_on vec_push > "$work/v.c"
    wrong '' save "$p" "$work/v.c" $o
done

# --- With a mount.

"$c" "$p" "$m" || fail "mount"
mounted=1
mode=mount
views

# 8. Settings that do not exist are no paths.
for d in colour=full users=big users= users=Signature =full users users=full/users=full \
    users=signature/uses=marker/users=marker detail=marker/detail=signature colour=full/users=signature \
    users=signature/colour=full; do
    for f in "$d" "$d/depends_on/vec_push.c" "$d/src.c" "$d/module/demo.c" "$d/module"; do
        ls -d "$m/query/$f" > /dev/null 2> "$work/err" && fail "$f exists"
        grep -q 'No such file' "$work/err" || fail "$f: $(cat "$work/err")"
    done
done

# 15. What is listed.
[ "$(ls -A "$m/query" | tr '\n' ' ')" = 'check checked depends_on errors failed module prefix related_to saved src.c with_dep ' ] ||
    fail "ls query: $(ls -A "$m/query")"
for d in users=signature targets=marker uses=full detail=signature/targets=marker users=signature/uses=marker/targets=full; do
    [ -d "$m/query/$d" ] || fail "$d is not a directory"
    [ "$(ls -A "$m/query/$d" | tr '\n' ' ')" = 'depends_on module prefix related_to src.c with_dep ' ] ||
        fail "ls $d: $(ls -A "$m/query/$d")"
    [ "$(ls -A "$m/query/$d/module" | tr '\n' ' ')" = 'demo.c lib_1.c ' ] || fail "ls $d/module: $(ls -A "$m/query/$d/module")"
    for f in errors failed saved check checked; do
        ls -d "$m/query/$d/$f" > /dev/null 2> "$work/err" && fail "$d/$f exists"
        grep -q 'No such file' "$work/err" || fail "$d/$f: $(cat "$work/err")"
    done
done

# 16. ccoup query gives the same view as the mount, and as without it.
for a in 'targets=signature|module demo' 'targets=marker users=signature|src' 'users=signature|depends_on vec_push' \
    'detail=marker|related_to vec_push' 'uses=signature|with_dep vec_push' 'targets=signature|prefix u' \
    'targets=signature users=signature uses=signature|module lib_1'; do
    s=${a%%|*} qy=${a#*|}
    mode=mount; view "$work/path.c" "$s" $qy
    mode=query; view "$work/query.c" "$s" $qy
    body "$work/none $s $qy.c" > "$work/a"
    body "$work/path.c" | diff -u "$work/a" - || fail "$s $qy: not the same in the mount as without it"
    body "$work/query.c" | diff -u "$work/a" - || fail "$s $qy: ccoup query is not the same in the mount as without it"
    [ "$(first "$work/query.c")" = "$(first "$work/path.c")" ] || fail "$s $qy: first line of ccoup query in the mount"
    first "$work/none $s $qy.c" | grep -q "^$(first "$work/path.c"), not mounted [0-9a-f]\{8\}$" ||
        fail "$s $qy: first line without the mount"
done
mode=query
check users=signature 'depends_on vec_push' "$roles_depends_on"
check 'targets=marker users=signature' src '*'
check targets=signature 'module demo' '*'

# 2 and 4. Errors in code are only shown in full blocks.
mode=mount
sed 's/vec_pushes++;/vec_pushes += ;/' "$m/query/prefix/vec_push.c" > "$work/v.c"
cat "$work/v.c" > "$m/query/prefix/vec_push.c" || fail "save with an error"
grep -q '^// ccoup error ' "$m/query/prefix/vec_push.c" || fail "the test needs an error in vec_push"
for s in targets=signature targets=marker; do
    view "$work/v.c" $s prefix vec_push
    grep '^// ccoup error' "$work/v.c" && fail "an error at level ${s#*=}"
    check $s 'prefix vec_push' '*'
    check $s 'depends_on vec_push' "$roles_depends_on"
done
check users=signature 'depends_on vec_push' "$roles_depends_on"
grep -q '^// ccoup error ' "$work/v.c" || fail "no error in full"
fusermount3 -u "$m"
mounted=
echo "levels: all tests passed"
