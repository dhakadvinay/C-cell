#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"

// Helper to push tokens. Keeping track of tail for O(1) inserts.
// Helper to push tokens. Keeping track of tail for O(1) inserts.
Token *add_token(Token *tail, TokenType type, const char *val)
{
    Token *node = malloc(sizeof(Token));
    node->type = type;
    
    // Replaced strdup with malloc and strcpy
    if (val) 
    {
        node->val = malloc(strlen(val) + 1);
        if (node->val) 
        {
            strcpy(node->val, val);
        }
    } 
    else 
    {
        node->val = NULL;
    }
    
    node->next = NULL;

    if (tail)
        tail->next = node;

    return node;
}


void free_tokens(Token *head)
{
    Token *curr = head;
    while (curr)
    {
        Token *nxt = curr->next;
        if (curr->val)
            free(curr->val);
        free(curr);
        curr = nxt;
    }
}


Token *tokenize(char *input)
{
    Token *head = NULL, *tail = NULL;
    int i = 0;

    // Buffer for parsing words/quotes (max size is the whole input)
    char *buf = malloc(strlen(input) + 1);
    int b_idx = 0;

    int in_sq = 0, in_dq = 0, lex_err = 0;

    while (input[i] != '\0' && input[i] != '\n')
    {
        char c = input[i];

        if (!in_sq && !in_dq)
        {
            // Skip trailing/leading spaces
            if (c == ' ' || c == '\t')
            {
                i++;
                continue;
            }

            // Single char operators
            if (c == '|')
            {
                tail = add_token(tail, TOKEN_PIPE, "|");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            
            if (c == '<')
            {
                tail = add_token(tail, TOKEN_LT, "<");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            if (c == '&')
            {
                tail = add_token(tail, TOKEN_AMP, "&");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            if (c == ';')
            {
                tail = add_token(tail, TOKEN_SEMI, ";");
                if (!head)
                    head = tail;
                i++;
                continue;
            }

            // Maximal munch for >> vs >
            if (c == '>')
            {
                if (input[i + 1] == '>')
                {
                    tail = add_token(tail, TOKEN_GTGT, ">>");
                    i += 2;
                }
                else
                {
                    tail = add_token(tail, TOKEN_GT, ">");
                    i++;
                }
                if (!head)
                    head = tail;
                continue;
            }

            // Word parsing starts here
            if (c == ' ' || c == '\t' || c == '|' || c == '&' || c == ';' || c == '<' || c == '>')
            {
                break; // Hit a delimiter, stop building this word
            }
            else if (c == '\\')
            {
                i++; // Skip the slash, grab the next char literally
                if (input[i] == '\0' || input[i] == '\n')
                {
                    lex_err = 1;
                    break;
                }
                buf[b_idx++] = input[i];
            }
            else if (c == '\'')
            {
                in_sq = 1;
            }
            else if (c == '"')
            {
                in_dq = 1;
            }
            else
            {
                buf[b_idx++] = c;
            }
        }
        else if (in_sq)
        {
            if (c == '\'')
                in_sq = 0;
            else
                buf[b_idx++] = c;
        }
        else if (in_dq)
        {
            if (c == '"')
                in_dq = 0;
            else if (c == '\\')
            {
                i++;
                if (input[i] == '\0' || input[i] == '\n')
                {
                    lex_err = 1;
                    break;
                }
                if (input[i] == '"' || input[i] == '\\')
                    buf[b_idx++] = input[i];
                else
                {
                    buf[b_idx++] = '\\';
                    buf[b_idx++] = input[i];
                }
            }
            else
            {
                buf[b_idx++] = c;
            }
        }
        i++;
    }

    // Catch unmatched quotes or trailing slashes
    if (in_sq || in_dq || lex_err)
    {
        printf("cshell: invalid syntax\n");
        free(buf);
        free_tokens(head);
        return NULL;
    }

    // Dump whatever is left in the buffer into a WORD token
    if (b_idx > 0)
    {
        buf[b_idx] = '\0';
        tail = add_token(tail, TOKEN_WORD, buf);
        if (!head)
            head = tail;
    }

    free(buf);
    return head;
}