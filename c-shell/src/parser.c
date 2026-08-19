#include <stdio.h>
#include "parser.h"

int validate_grammar(Token *head) {
    // empty lines are valid per spec
    if (!head) return 1; 

    // Command gotta start with an actual word
    if (head->type != TOKEN_WORD) return 0;// find the invalid input to the terminal based on the rule that the first word can't be special characters 

    Token *curr = head;
    
    while (curr) {
        // Redirections, pipes, and semis MUST have a word after them
        if (curr->type == TOKEN_PIPE || curr->type == TOKEN_SEMI || 
            curr->type == TOKEN_LT || curr->type == TOKEN_GT || curr->type == TOKEN_GTGT) {
            
            if (!curr->next || curr->next->type != TOKEN_WORD) return 0;
        }
        
        // Background operator '&' can be the end, but if it continues, it needs a word
        if (curr->type == TOKEN_AMP) {
            if (curr->next && curr->next->type != TOKEN_WORD) return 0;
        }

        curr = curr->next;
    }

    return 1; // Survived all checks
}