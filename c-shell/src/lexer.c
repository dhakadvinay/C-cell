#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static Token* create_token(TokenType type, const char *value) {
    Token *t = malloc(sizeof(Token));
    t->type = type;
    t->value = value ? strdup(value) : NULL;
    t->next = NULL;
    return t;
}

void free_tokens(Token *head) {
    while (head) {
        Token *tmp = head;
        head = head->next;
        if (tmp->value) free(tmp->value);
        free(tmp);
    }
}

Token* tokenize_input(const char *input) {
    Token *head = NULL, *tail = NULL;
    char buffer[4096];
    int buf_idx = 0;
    
    typedef enum { NORMAL, IN_SQ, IN_DQ } State;
    State state = NORMAL;
    
    int i = 0;
    while (input[i] != '\0') {
        char c = input[i];

        if (state == NORMAL) {
            if (c == '\\') {
                i++;
                if (input[i] == '\0') {
                    printf("cshell: invalid syntax\n");
                    free_tokens(head);
                    return NULL;
                }
                buffer[buf_idx++] = input[i];
            } else if (c == '\'') {
                state = IN_SQ;
            } else if (c == '"') {
                state = IN_DQ;
            } else if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                if (buf_idx > 0) {
                    buffer[buf_idx] = '\0';
                    Token *t = create_token(TOKEN_WORD, buffer);
                    if (!head) head = tail = t; else { tail->next = t; tail = t; }
                    buf_idx = 0;
                }
            } else if (c == '|' || c == '&' || c == ';' || c == '<' || c == '>') {
                // Yield current word if exists
                if (buf_idx > 0) {
                    buffer[buf_idx] = '\0';
                    Token *t = create_token(TOKEN_WORD, buffer);
                    if (!head) head = tail = t; else { tail->next = t; tail = t; }
                    buf_idx = 0;
                }
                
                // Handle maximal munch for >>
                TokenType t_type;
                if (c == '>') {
                    if (input[i+1] == '>') {
                        t_type = TOKEN_GTGT;
                        i++;
                    } else {
                        t_type = TOKEN_GT;
                    }
                } else if (c == '|') t_type = TOKEN_PIPE;
                else if (c == '&') t_type = TOKEN_AMP;
                else if (c == ';') t_type = TOKEN_SEMI;
                else t_type = TOKEN_LT; // '<'

                Token *t = create_token(t_type, NULL);
                if (!head) head = tail = t; else { tail->next = t; tail = t; }
            } else {
                buffer[buf_idx++] = c;
            }
        } else if (state == IN_SQ) {
            if (c == '\'') state = NORMAL;
            else buffer[buf_idx++] = c;
        } else if (state == IN_DQ) {
            if (c == '\\') {
                i++;
                if (input[i] == '\0') {
                    printf("cshell: invalid syntax\n");
                    free_tokens(head);
                    return NULL;
                }
                if (input[i] == '"' || input[i] == '\\') {
                    buffer[buf_idx++] = input[i];
                } else {
                    buffer[buf_idx++] = '\\';
                    buffer[buf_idx++] = input[i];
                }
            } else if (c == '"') {
                state = NORMAL;
            } else {
                buffer[buf_idx++] = c;
            }
        }
        i++;
    }

    if (state != NORMAL) {
        printf("cshell: invalid syntax\n");
        free_tokens(head);
        return NULL;
    }

    if (buf_idx > 0) {
        buffer[buf_idx] = '\0';
        Token *t = create_token(TOKEN_WORD, buffer);
        if (!head) head = tail = t; else { tail->next = t; tail = t; }
    }

    return head;
}