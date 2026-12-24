// ccoup
#include "kilo/function_editorFileWasModified.h"
#include "kilo/global_E.h"
int editorFileWasModified(void) {
    return E.dirty;
}
