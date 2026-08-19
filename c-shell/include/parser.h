#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

// 1 = valid, 0 = syntax error
int validate_grammar(Token *head);

#endif