#ifndef LEXER_H
#define LEXER_H

typedef enum {
    tokenword, 
    tokenpipe, 
    tokenamp,  
    tokensemi, 
    tokenlt,   
    tokengt,   
    tokengtgt  
} tokentype;

typedef struct token {
    tokentype type;
    char *val;            
    struct token *next;
} token;

token* tokenize(char *input);
void freetokens(token *head);

#endif