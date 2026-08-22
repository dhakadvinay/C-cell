#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"

token *addtoken(token *tail, tokentype type, const char *val)
{
    token *node = malloc(sizeof(token));
    node->type = type;

    if (val)
    {
        node->val = malloc(strlen(val) + 1);
        if (node->val)
            strcpy(node->val, val);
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

void freetokens(token *head)
{
    token *curr = head;
    while (curr)
    {
        token *nxt = curr->next;
        if (curr->val)
            free(curr->val);
        free(curr);
        curr = nxt;
    }
}

token *tokenize(char *input)
{
    token *head = NULL, *tail = NULL;
    int i = 0;
    char *buf = malloc(strlen(input) + 1);
    int bidx = 0;
    int insq = 0, indq = 0, lexerr = 0;

    while (input[i] != '\0' && input[i] != '\n')
    {
        char c = input[i];

        if (!insq && !indq)
        {

            // FIX: If we hit a space or an operator, finalize the current word in the buffer!
            if (c == ' ' || c == '\t' || c == '|' || c == '&' || c == ';' || c == '<' || c == '>')
            {
                if (bidx > 0)
                {
                    buf[bidx] = '\0';
                    tail = addtoken(tail, tokenword, buf);
                    if (!head)
                        head = tail;
                    bidx = 0; // Reset index for the next word
                }
            }

            if (c == ' ' || c == '\t')
            {
                i++;
                continue;
            }
            if (c == '|')
            {
                tail = addtoken(tail, tokenpipe, "|");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            if (c == '<')
            {
                tail = addtoken(tail, tokenlt, "<");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            if (c == '&')
            {
                tail = addtoken(tail, tokenamp, "&");
                if (!head)
                    head = tail;
                i++;
                continue;
            }
            if (c == ';')
            {
                tail = addtoken(tail, tokensemi, ";");
                if (!head)
                    head = tail;
                i++;
                continue;
            }

            if (c == '>')
            {
                if (input[i + 1] == '>')
                {
                    tail = addtoken(tail, tokengtgt, ">>");
                    i += 2;
                }
                else
                {
                    tail = addtoken(tail, tokengt, ">");
                    i++;
                }
                if (!head)
                    head = tail;
                continue;
            }

            // Normal character processing
            if (c == '\\')
            {
                i++;
                if (input[i] == '\0' || input[i] == '\n')
                {
                    lexerr = 1;
                    break;
                }
                buf[bidx++] = input[i];
            }
            else if (c == '\'')
                insq = 1;
            else if (c == '"')
                indq = 1;
            else
                buf[bidx++] = c;
        }
        else if (insq)
        {
            if (c == '\'')
                insq = 0;
            else
                buf[bidx++] = c;
        }
        else if (indq)
        {
            if (c == '"')
                indq = 0;
            else if (c == '\\')
            {
                i++;
                if (input[i] == '\0' || input[i] == '\n')
                {
                    lexerr = 1;
                    break;
                }
                if (input[i] == '"' || input[i] == '\\')
                    buf[bidx++] = input[i];
                else
                {
                    buf[bidx++] = '\\';
                    buf[bidx++] = input[i];
                }
            }
            else
                buf[bidx++] = c;
        }
        i++;
    }

    if (insq || indq || lexerr)
    {
        printf("cshell: invalid syntax\n");
        free(buf);
        freetokens(head);
        return NULL;
    }

    // Catch the final word if the line ends without a trailing space
    if (bidx > 0)
    {
        buf[bidx] = '\0';
        tail = addtoken(tail, tokenword, buf);
        if (!head)
            head = tail;
    }

    free(buf);
    return head;
}