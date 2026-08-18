#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOKEN_WORD,
    TOKEN_PIPE,     // |
    TOKEN_AMP,      // &
    TOKEN_SEMI,     // ;
    TOKEN_LT,       // <
    TOKEN_GT,       // >
    TOKEN_GTGT      // >>
} TokenType;

typedef struct Token {
    TokenType type;
    char *value;
    struct Token *next;
} Token;

Token* tokenize_input(const char *input);
void free_tokens(Token *head);

#endif