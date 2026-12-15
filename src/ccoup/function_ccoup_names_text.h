// ccoup
#pragma once
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_strip_includes.h"
/* Make a text to look for undeclared names in: that of a file, without the
 * #include lines that Ccoup adds by itself. */
static int ccoup_names_text(struct ccoup_include_list *l, struct ccoup_buf *out, const struct ccoup_buf *text) {
  /* Macros that cannot be parsed if they are not known to be macros. */
  static const char prelude[] = "#include <assert.h>\n#include <inttypes.h>\n#include <stdalign.h>\n"
                                "#include <stdarg.h>\n#include <stdbool.h>\n#include <stddef.h>\n"
                                "#include <stdnoreturn.h>\n#line 1\n";
  int rc = ccoup_buf_str(out, prelude);
  return rc || !text->len ? rc : ccoup_strip_includes(l, out, text);
}
