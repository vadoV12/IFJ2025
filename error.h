#ifndef IFJ_25_ERROR_H
#define IFJ_25_ERROR_H

#pragma once

// Error codes according to assignment
typedef enum {
    NO_ERROR = 0,                        // No error
    LEXICAL_ERROR = 1,                   // Error in the program during lexical analysis (invalid structure of the current lexeme).
    SYNTACTIC_ERROR = 2,                 // Error in the program during syntactic analysis (invalid program syntax, missing skeleton, etc.).
    SEM_UNDEFINED_ERROR = 3,             // Semantic error – use of an undefined function or variable.
    SEM_REDEF_ERROR = 4,                 // Semantic error – redefinition of a function or variable.
    STATIC_SEM_PARAM_ERROR = 5,          // Static semantic error – unexpected number of arguments in a function call or incorrect parameter type in a built-in function.
    STATIC_SEM_COMPATIBILITY_ERROR = 6,  // Static semantic error – type incompatibility in arithmetic, string, and relational expressions.
    OTHER_SEM_ERROR = 10,                // Other semantic errors.
    RUNTIME_PARAM_ERROR = 25,            // Internal compiler error (i.e., not caused by the input program, e.g., memory allocation failure).
    RUNTIME_COMPATIBILITY_ERROR = 26,    // Run-time semantic error – incorrect parameter type in a built-in function.
    INTERNAL_ERROR = 99                  // Run-time semantic error – type incompatibility in arithmetic, string, and relational expressions
} error_code;

// Array declaration with code errors to prevent multiple definition error
extern const char* const ERROR_STRINGS[]; // The field is unique and global, all .c files use the same copy

#endif
