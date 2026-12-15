#!/bin/sh
# Checks that each name in the system symbol database is declared by its header.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
CC=${CC:-cc}
# Writes 4 files per header: its path, and 3 programs that use every name in a
# different way. A name is right if it compiles in one of them.
cat > "$work/gen.c" <<'END'
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_system_headers.h"
static void gen(int n, const char *kind, const char *use, const struct ccoup_system_header *h)
{
    char path[64], names[16384];
    snprintf(path, sizeof path, "%d.%s.c", n, kind);
    FILE *f = fopen(path, "w");
    fprintf(f, "#include <%s>\n#line 1 \"names\"\n", h->path);
    for (int t = 1; t >= 0; t--) {
        snprintf(names, sizeof names, "%s", t ? h->typedefs : h->names);
        for (char *w = strtok(names, " "); w; w = strtok(NULL, " ")) {
            fprintf(f, "\n#ifndef %s\n#line 1 \"%s %s\"\n", w, h->path, w);
            fprintf(f, t ? "typedef %s *t_%s;" : use, w, w);
            fprintf(f, "\n#endif\n");
        }
    }
    fclose(f);
}
int main(void)
{
    for (int n = 0; ccoup_system_headers[n].path; n++) {
        gen(n, "name", "extern __typeof__(%s) *c_%s;", &ccoup_system_headers[n]);
        gen(n, "struct", "extern char c_%2$s[sizeof(struct %1$s)];", &ccoup_system_headers[n]);
        gen(n, "union", "extern char c_%2$s[sizeof(union %1$s)];", &ccoup_system_headers[n]);
    }
}
END
$CC -w -I"$here/include" -o "$work/gen" "$work/gen.c" "$here/src/managed/global_ccoup_system_headers.c"
cd "$work"
./gen
for f in *.name.c; do
    n=${f%%.*}
    for kind in name struct union; do
        $CC -D_GNU_SOURCE -fsyntax-only -fmax-errors=0 $n.$kind.c 2> err.$kind || true
        grep -E 'error:' err.$kind | grep -E 'No such file|^/' && { echo "FAIL: $(head -1 $f)"; exit 1; }
        sed -n 's/^\([^:]*\):[0-9:]* error:.*/\1/p' err.$kind | sort -u > bad.$kind
    done
    comm -12 bad.name bad.struct | comm -12 - bad.union
done > wrong
[ ! -s wrong ] || { echo "FAIL: not declared by their header:"; cat wrong; exit 1; }
echo "system: all tests passed"
