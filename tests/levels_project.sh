# Sourced by plain.sh, levels.sh and levels_save.sh: makes the project that they view,
# with every kind of declaration, managed and unmanaged, comments, and code with errors.
# levels_project <example/demo> <new directory>
levels_project() {
    cp -r "$1" "$2"
    rm -f "$2/demo"
    (
        cd "$2"
        i=include/demo s=src/demo u=src/unmanaged
        # Comments above declarations, which full and signature show.
        sed -i 's,^void vec_push,/* Adds one. */\n&,' $s/function_vec_push.c
        sed -i 's,^int main,/* The program. */\n&,' $s/function_main.c
        sed -i 's,^struct vec,/* A vector. */\n&,' $i/struct_vec.h
        sed -i 's,^int vec_pushes,/* Counts pushes. */\n&,' $s/global_vec_pushes.c
        printf '// ccoup\n#pragma once\n/* Modes. */\nenum mode { MODE_A, MODE_B };\n' > $i/enum_mode.h
        printf '// ccoup\n#pragma once\n#include "demo/enum_mode.h"\n/* A mode. */\ntypedef enum mode mode_t2;\n' > $i/typedef_mode_t2.h
        printf '// ccoup\n#include "demo/function_get_mode.h"\n#include "demo/enum_mode.h"\n#include "demo/typedef_mode_t2.h"\nmode_t2 get_mode(void) { return MODE_A; }\n' > $s/function_get_mode.c
        printf '// ccoup\n#pragma once\n#include "demo/typedef_mode_t2.h"\nmode_t2 get_mode(void);\n' > $i/function_get_mode.h
        # A global with a value, and a function that is called like a level.
        printf '// ccoup\n#include "demo/global_start_level.h"\n/* Where it starts. */\nint start_level = 3;\n' > $s/global_start_level.c
        printf '// ccoup\n#pragma once\nextern int start_level;\n' > $i/global_start_level.h
        printf '// ccoup\n#include "demo/function_signature.h"\n#include "demo/global_start_level.h"\nint signature(void) { return start_level; }\n' > $s/function_signature.c
        printf '// ccoup\n#pragma once\nint signature(void);\n' > $i/function_signature.h
        # Another user of vec_push, and two functions that use each other.
        printf '// ccoup\n#include "demo/function_vec_fill.h"\n#include "demo/function_vec_push.h"\nvoid vec_fill(struct vec *v) { vec_push(v, 1); }\n' > $s/function_vec_fill.c
        printf '// ccoup\n#pragma once\n#include "demo/struct_vec.h"\nvoid vec_fill(struct vec *v);\n' > $i/function_vec_fill.h
        printf '// ccoup\n#include "demo/function_ping.h"\n#include "demo/function_pong.h"\nint ping(int n) { return n ? pong(n - 1) : 0; }\n' > $s/function_ping.c
        printf '// ccoup\n#pragma once\nint ping(int n);\n' > $i/function_ping.h
        printf '// ccoup\n#include "demo/function_pong.h"\n#include "demo/function_ping.h"\nint pong(int n) { return n ? ping(n - 1) : 1; }\n' > $s/function_pong.c
        printf '// ccoup\n#pragma once\nint pong(int n);\n' > $i/function_pong.h
        # A struct and a function with the same name, so the function is a target that uses one.
        printf '// ccoup\n#pragma once\nstruct item { int n; };\n' > $i/struct_item.h
        printf '// ccoup\n#include "demo/function_item.h"\nint item(struct item *it) { return it->n; }\n' > $s/function_item.c
        printf '// ccoup\n#pragma once\n#include "demo/struct_item.h"\nint item(struct item *it);\n' > $i/function_item.h
        # Errors in a body, and before it.
        printf '// ccoup\n#pragma once\n#include "demo/struct_vec.h"\nstatic int vec_bad(struct vec *v) { return v->len + ; }\n' > $s/function_vec_bad.h
        printf '// ccoup\n#pragma once\n#include "demo/struct_vec.h"\nstatic int vec_bad2(struct vec *v, ) { return v->len; }\n' > $s/function_vec_bad2.h
        # A second module.
        mkdir src/lib_1 include/lib_1
        printf '// ccoup\n#include "lib_1/function_one.h"\nint one(void) { return 1; }\n' > src/lib_1/function_one.c
        printf '// ccoup\n#pragma once\nint one(void);\n' > include/lib_1/function_one.h
        # Unmanaged code of every kind.
        cat > $u/u.c <<'END'
/* about u */
struct ust { int a; };
typedef struct ust ust_t;
static int ug = 3;
union uu { int a; float f; };
enum ue { UE_A, UE_B };
/* rec */
int urec(int n) { return n ? urec(n - 1) + ug : 0; }
int uv = 5, uw;
static int uhelp(int x) { return x; }
int utwice(int x) { return uhelp(x) * 2; }
int uval = 7;
END
        cat > $u/u2.c <<'END'
typedef struct utw { int b; } utw_t;
int utw(utw_t *t) { return t->b; }
typedef struct uq { int c; } uq_t;
END
        cat > $u/um.c <<'END'
#include "demo/struct_vec.h"
#include "demo/function_vec_push.h"
void um_old(struct vec *);
void um(struct vec *v) { um_old(v); }
/* keep */
void um_old(struct vec *v) { vec_push(v, 1); }
int after;
END
    )
}
