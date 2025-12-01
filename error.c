#include "error.h"

const char *const ERROR_STRINGS[] = {[0] = "NO_ERROR",
                                     [1] = "LEXICAL_ERROR",
                                     [2] = "SYNTACTIC_ERROR",
                                     [3] = "SEM_UNDEFINED_ERROR",
                                     [4] = "SEM_REDEF_ERROR",
                                     [5] = "STATIC_SEM_PARAM_ERROR",
                                     [6] = "STATIC_SEM_COMPATIBILITY_ERROR",
                                     [10] = "OTHER_SEM_ERROR",
                                     [25] = "RUNTIME_PARAM_ERROR",
                                     [26] = "RUNTIME_COMPATIBILITY_ERROR",
                                     [99] = "INTERNAL_ERROR"};
