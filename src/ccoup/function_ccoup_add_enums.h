// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_add_symbol.h"
#include "function_ccoup_add_symbols.h"
#include "function_ccoup_change_lookup.h"
/* Add the constants of all managed enums to l->symbols. */
static void ccoup_add_enums(struct ccoup_include_list *l) {
  ccoup_add_symbols(l, "include", "", "enum_");
  for (const struct ccoup_change_list *p = l->plan; p; p = p->base) {
    for (size_t i = 0; i < p->n && !l->rc; i++) {
      const struct ccoup_change *c = &p->v[i];
      char quoted[PATH_MAX];
      if (!c->text || strncmp(c->path, "include/", 8) != 0 || strncmp(strrchr(c->path, '/'), "/enum_", 6) != 0 ||
          ccoup_change_lookup(l->plan, c->path) != c) { /* a later plan has another text */
        continue;
      }
      snprintf(quoted, sizeof quoted, "\"%s\"", c->path + 8);
      l->include = quoted;
      struct ccoup_parse_options options = {
        .decl = ccoup_add_symbol,
        .arg = l,
        .quiet = 1,
        .text = c->text,
      };
      int rc = ccoup_parse_file(l->project, c->path, &options);
      if (rc < 0 && !l->rc) {
        l->rc = rc;
      }
    }
  }
}
