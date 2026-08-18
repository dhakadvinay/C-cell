#include "parser.h"
#include <stdio.h>

bool validate_grammar(Token *head) {
    if (!head) return true; // Empty line is valid

    typedef enum { EXPECT_LINE, IN_ARG, EXPECT_CMD, EXPECT_TGT, EXPECT_BG } State;
    State state = EXPECT_LINE;

    Token *curr = head;
    while (curr) {
        switch (state) {
            case EXPECT_LINE:
                if (curr->type == TOKEN_WORD) state = IN_ARG;
                else goto invalid;
                break;
            case IN_ARG:
                if (curr->type == TOKEN_WORD) state = IN_ARG;
                else if (curr->type == TOKEN_LT || curr->type == TOKEN_GT || curr->type == TOKEN_GTGT) state = EXPECT_TGT;
                else if (curr->type == TOKEN_PIPE || curr->type == TOKEN_SEMI) state = EXPECT_CMD;
                else if (curr->type == TOKEN_AMP) state = EXPECT_BG;
                break;
            case EXPECT_CMD:
            case EXPECT_TGT:
                if (curr->type == TOKEN_WORD) state = IN_ARG;
                else goto invalid;
                break;
            case EXPECT_BG:
                if (curr->type == TOKEN_WORD) state = IN_ARG;
                else goto invalid;
                break;
        }
        curr = curr->next;
    }

    // Terminal states check (ε is valid from ARG, BG, and LINE)
    if (state == IN_ARG || state == EXPECT_BG || state == EXPECT_LINE) {
        return true;
    }

invalid:
    printf("cshell: invalid syntax\n");
    return false;
}