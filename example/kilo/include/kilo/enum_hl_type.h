// ccoup
#pragma once
/* Syntax highlight types */
enum hl_type {
    HL_NORMAL = 0,
    HL_NONPRINT = 1,
    HL_COMMENT = 2,   /* Single line comment. */
    HL_MLCOMMENT = 3, /* Multi-line comment. */
    HL_KEYWORD1 = 4,
    HL_KEYWORD2 = 5,
    HL_STRING = 6,
    HL_NUMBER = 7,
    HL_MATCH = 8      /* Search match. */
};
