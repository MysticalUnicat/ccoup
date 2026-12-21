#!/bin/sh
# Checks that views without settings are what they were before views had settings and
# levels: tests/plain.expected was printed by the build before that (e3516f2).
#   sh tests/plain.sh                     compare with tests/plain.expected
#   sh tests/plain.sh --print [<ccoup>]   print what to compare, with this ccoup
set -eu
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
c=$here/ccoup print=
if [ "${1:-}" = --print ]; then print=1 c=${2:-$c}; fi
work=$(mktemp -d)
p=$work/demo m=$work/mnt mounted=
trap '[ -z "$mounted" ] || fusermount3 -u "$m" 2>/dev/null || fusermount3 -uz "$m" 2>/dev/null || :; rm -rf --one-file-system "$work"' EXIT
trap 'exit 1' HUP INT TERM
fail() { echo "FAIL: $*"; exit 1; }
. "$here/tests/levels_project.sh"
levels_project "$here/example/demo" "$p"
mkdir "$m"

# Ids are made anew for every view in a mount; everything else is compared.
no_id() { sed '1s/^\(.. ccoup view \)[0-9a-f]\{8\}:/\1XXXXXXXX:/'; }
queries='src
module demo
module lib_1
prefix u
prefix vec_
prefix nothing
with_dep vec_push
depends_on vec_push
related_to vec_push
related_to ping
depends_on item
with_dep item
depends_on MODE_A
depends_on mode_t2
depends_on utw_t
with_dep utw
with_dep utw_t
depends_on um_old
with_dep urec
depends_on urec
depends_on signature
depends_on start_level
with_dep vec_bad2'
print_views() { # print_views <how>
    echo "$queries" | while read -r q; do
        echo "=== $1: $q"
        case $1 in
        path) case $q in src) f=src.c ;; *) f=$(echo "$q" | tr ' ' /).c ;; esac
              cat "$m/query/$f" ;;
        *) "$c" query "$p" $q ;;
        esac | no_id
    done
}
{
    print_views 'not mounted'
    "$c" "$p" "$m" || fail "mount"
    mounted=1
    print_views 'query in the mount'
    print_views path
    echo "=== /src/demo.c"; no_id < "$m/src/demo.c"
    echo "=== /src.c"; no_id < "$m/src.c"
    echo "=== ls /query"; ls "$m/query"
    # With an error that a save leaves in the code.
    sed 's/vec_pushes++;/vec_pushes += ;/' "$m/query/prefix/vec_push.c" > "$work/v.c"
    cat "$work/v.c" > "$m/query/prefix/vec_push.c" || fail "save with an error"
    echo "=== an error"; no_id < "$m/query/prefix/vec_push.c"
    echo "=== an error with query"; "$c" query "$p" prefix vec_push | no_id
    fusermount3 -u "$m"
    mounted=
} > "$work/got"
if [ -n "$print" ]; then
    cat "$work/got"
    exit 0
fi
diff -u "$here/tests/plain.expected" "$work/got" || fail "views without settings are not as before"
echo "plain: all tests passed"
