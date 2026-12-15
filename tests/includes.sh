#!/bin/sh
# Checks the #include lines `ccoup includes` works out.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
p=$work/proj
mkdir -p "$p/include/p" "$p/src/managed" "$p/src/unmanaged/lib"
check() { # check <expected includes>, with the file on stdin
    cat > "$p/src/managed/function_f.c"
    timeout 20 "$here/ccoup" includes "$p" src/managed/function_f.c > "$work/got" ||
        fail "exit status for: $(cat "$p/src/managed/function_f.c")"
    printf '%s' "$1" | sed 's/^/#include /' | diff -u - "$work/got" || fail "wrong includes"
}
for d in function_f function_one function_both global_both global_hook global_count \
         struct_thing typedef_number typedef_handler function_index; do
    : > "$p/include/p/$d.h"
done
: > "$p/src/managed/function_helper.h"
echo 'enum color { RED, GREEN = 5 };' > "$p/include/p/enum_color.h"
echo 'typedef struct lib_s lib_t; int lib_open(lib_t **); enum { LIB_ON }; struct lib_s { int x; };' > "$p/src/unmanaged/lib/lib.h"

# Managed names, by file name.
check '"p/function_f.h"
"p/enum_color.h"
"p/function_one.h"
"p/global_count.h"
"p/global_hook.h"
"p/struct_thing.h"
"p/typedef_number.h"
"function_helper.h"
' <<'END'
int f(struct thing *t)
{
    number n = one(count) + helper();
    hook(GREEN);
    return f(t) + n;
}
END
check '"p/function_f.h"
"p/function_both.h"
' <<'END'
int f(void) { return both(); }
END
check '"p/function_f.h"
"p/global_both.h"
' <<'END'
int f(void) { return both; }
END

# Local names are not looked up, even if they look like types.
check '"p/function_f.h"
' <<'END'
enum mine { RED };
struct thing { int count; struct thing *next; };
int f(int one, int handler)
{
    int number = 2, open = RED;
    number * handler;
    { int hook = number; one = hook; }
    struct thing t = {.count = 1};
    for (int both = 0; both < open; both++)
        goto count;
count:
    return t.count + one * number + sizeof "strlen(GREEN)";
}
END
# ... but only in their scope.
check '"p/function_f.h"
"p/global_count.h"
' <<'END'
int f(void) { { int count = 1; } return count; }
END

# System names; the project's own come first.
check '"p/function_f.h"
<errno.h>
<inttypes.h>
<stdarg.h>
<stdbool.h>
<stddef.h>
<stdint.h>
<stdio.h>
<string.h>
<sys/stat.h>
"p/function_index.h"
' <<'END'
bool f(const char *fmt, ...)
{
    va_list ap;
    struct stat st;
    va_start(ap, fmt);
    uint64_t n = va_arg(ap, uint64_t);
    size_t o = offsetof(struct stat, st_size);
    printf("%" PRIu64 " %zu\n", n, o + strlen(fmt));
    errno = 0;
    index();
    return stat(fmt, &st) == 0 && S_ISDIR(st.st_mode) ? true : false;
}
END

# Unmanaged headers.
check '"p/function_f.h"
"../unmanaged/lib/lib.h"
' <<'END'
int f(void) { lib_t *l; return lib_open(&l) == LIB_ON; }
END

# Wrong and useless includes go; unknown headers are the user's and stay.
echo 'typedef int ext_t;' > "$p/ext.h"
check '"p/function_f.h"
<stdlib.h>
"p/global_count.h"
"../../ext.h"
' <<'END'
#include <string.h>
  # include "p/function_one.h"
#include "../../ext.h"
int f(void) { ext_t x = ext_call(); exit(count + x); }
END

# -D options need no include.
echo 'int f(void) { return LEVEL; }' > "$p/src/managed/function_f.c"
"$here/ccoup" includes "$p" src/managed/function_f.c -DLEVEL=3 > "$work/got" || fail "-D macro unknown"

# Unknown names and broken code are reported, with what could be found.
echo 'int f(void) { return nowhere(count); }' > "$p/src/managed/function_f.c"
"$here/ccoup" includes "$p" src/managed/function_f.c > "$work/got" 2> "$work/err" && fail "unknown name accepted"
grep -q 'nothing declares nowhere' "$work/err" || fail "unknown name not reported"
grep -q global_count "$work/got" || fail "known name lost"
printf 'int g(void) { return one(); }\nint f(void) { return (; }\n' > "$p/src/managed/function_f.c"
"$here/ccoup" includes "$p" src/managed/function_f.c > "$work/got" 2> "$work/err" && fail "broken code accepted"
grep -q 'function_f.c:2:' "$work/err" || { cat "$work/err"; fail "wrong line for syntax error"; }
grep -q function_one "$work/got" || fail "includes lost because of a syntax error"
echo "includes: all tests passed"
