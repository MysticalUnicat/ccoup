// ccoup
#pragma once
#include "ccoup/typedef_parsed_decl_fn.h"
struct request {
    const char *path;
    parsed_decl_fn *fn;
    void *arg;
};
