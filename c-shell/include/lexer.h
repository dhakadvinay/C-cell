#ifndef LEXER_H
#define LEXER_H

// The required token types for OSN MP1
typedef enum {
    TOKEN_WORD, // Commands, args, quoted strings
    TOKEN_PIPE, // |
    TOKEN_AMP,  // &
    TOKEN_SEMI, // ;
    TOKEN_LT,   // <
    TOKEN_GT,   // >
    TOKEN_GTGT  // >>
} TokenType;

// Basic linked list node for the token stream
typedef struct Token {
    TokenType type;
    char *val;            // Storing the actual string here
    struct Token *next;
} Token;

Token* tokenize(char *input);
void free_tokens(Token *head);

#endif