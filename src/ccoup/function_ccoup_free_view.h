// ccoup
#pragma once
#include <stdlib.h>
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_free_blocks.h"
#include "function_ccoup_free_files.h"
static void ccoup_free_view(struct ccoup_view *v) {
  if (!v) {
    return;
  }
  ccoup_free_blocks(v);
  ccoup_free_files(v);
  free(v->query);
  free(v->text.data);
  free(v->failed);
  free(v->reason);
  free(v->report);
  free(v->checked);
  free(v);
}
