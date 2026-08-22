#ifndef EXECUTE_H
#define EXECUTE_H

#include "lexer.h"

#define MAX_ARGS 128
#define MAX_FILES 64

typedef struct {
    char *argv[MAX_ARGS];
    int argc;
    
    char *infiles[MAX_FILES];
    int inc;
    
    char *outfiles[MAX_FILES];
    int append[MAX_FILES]; // 1 for >>, 0 for >
    int outc;
} cmdstage;

// This completely replaces execext
void execpipe(token *start);

#endif