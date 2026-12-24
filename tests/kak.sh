#!/bin/sh
# Checks that tools/ccoup.kak looks at the saves of every kind of view, with settings too,
# and not at checks.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
fail() { echo "FAIL: $*"; exit 1; }
hook=$(grep '^hook .* BufWritePost ' "$here/tools/ccoup.kak") || fail "no hook"
pattern=$(echo "$hook" | sed 's/^hook .* BufWritePost \(.*\) %{$/\1/')
[ -n "$pattern" ] && [ "$pattern" != "$hook" ] || fail "the test cannot find the pattern in: $hook"
# Kakoune matches the filter of a hook against the whole name of the file.
python3 -I -c 'import re, sys
pattern = re.compile(sys.argv[1])
bad = [path for path in sys.argv[2:] if not pattern.fullmatch(path)]
if bad:
    sys.exit("not matched: " + ", ".join(bad))' "$pattern" \
    /mnt/query/depends_on/vec_push.c /mnt/query/prefix/vec_.c /mnt/query/with_dep/vec_push.c \
    /mnt/query/related_to/vec_push.c /mnt/query/module/demo.c /mnt/query/src.c /mnt/src/demo.c /mnt/src.c \
    /mnt/query/users=signature/depends_on/vec_push.c /mnt/query/uses=marker/with_dep/vec_push.c \
    /mnt/query/targets=signature/prefix/vec_.c /mnt/query/detail=marker/related_to/vec_push.c \
    /mnt/query/targets=signature/module/demo.c /mnt/query/targets=marker/src.c \
    /mnt/query/users=signature/uses=marker/depends_on/vec_push.c \
    /mnt/query/uses=marker/users=signature/related_to/vec_push.c \
    /mnt/query/targets=signature/detail=marker/prefix/vec_.c \
    /mnt/query/targets=signature/users=full/module/lib_1.c /mnt/query/detail=signature/targets=marker/src.c ||
    fail "the hook misses views"
# Nor what is written there to check a view, which is not saved, so it has no reason to show.
# Also not with "check" elsewhere in the path, where it is a view.
python3 -I -c 'import re, sys
pattern = re.compile(sys.argv[1])
paths = sys.argv[2:]
cut = paths.index("--")
bad = [path for path in paths[:cut] if pattern.fullmatch(path)]
bad += ["not matched: " + path for path in paths[cut + 1:] if not pattern.fullmatch(path)]
if bad:
    sys.exit(", ".join(bad))' "$pattern" \
    /mnt/query/check/1a2b3c4d.c /mnt/query/check/00000000.c /query/check/1a2b3c4d.c \
    /mnt/query/checked/1a2b3c4d/report /mnt/query/failed/1a2b3c4d/current.c -- \
    /mnt/query/depends_on/check.c /mnt/query/prefix/check.c /mnt/query/module/check.c /mnt/src/check.c \
    /mnt/query/users=signature/depends_on/check.c /mnt/check/query/depends_on/vec_push.c \
    /check/query/src.c /mnt/query/check/query/prefix/vec_.c ||
    fail "the hook matches a check, or misses views"
echo "kak: all tests passed"
