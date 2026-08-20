#ifndef BUILTIN_H
#define BUILTIN_H

#include "lexer.h"

void exechop(const char *arg);
void execreveal(token *args);
void execpeek(token *args);

#endif