#ifndef IFJ_25_ERROR_H
#define IFJ_25_ERROR_H

#pragma once

typedef enum {
    NO_ERROR = 0,                        
    LEXICAL_ERROR = 1,                   
    SYNTACTIC_ERROR = 2,                 
    SEM_UNDEFINED_ERROR = 3,            
    SEM_REDEF_ERROR = 4,                 
    STATIC_SEM_PARAM_ERROR = 5,          
    STATIC_SEM_COMPATIBILITY_ERROR = 6,  
    OTHER_SEM_ERROR = 10,                
    RUNTIME_PARAM_ERROR = 25,            
    RUNTIME_COMPATIBILITY_ERROR = 26,   
    INTERNAL_ERROR = 99                  
} error_code;

extern const char* const ERROR_STRINGS[]; 

#endif
