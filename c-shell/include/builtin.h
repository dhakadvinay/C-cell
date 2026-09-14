#ifndef BUILTIN_H
#define BUILTIN_H

#include "parser.h"

void exechop(const char *path);
void execreveal(token *args);
void execpeek(token *args);
void execlocate(token *args);

void execactivities(token *args);
void execping(token *args);
void execresume(token *args);

#endif