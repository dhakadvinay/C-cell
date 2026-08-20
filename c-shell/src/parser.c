#include <stdio.h>
#include "parser.h"

int validgram(token *head) {
    if (!head) return 1; 
    if (head->type != tokenword) return 0;

    token *curr = head;
    
    while (curr) {
        if (curr->type == tokenpipe || curr->type == tokensemi || 
            curr->type == tokenlt || curr->type == tokengt || curr->type == tokengtgt) {
            if (!curr->next || curr->next->type != tokenword) return 0;
        }
        
        if (curr->type == tokenamp) {
            if (curr->next && curr->next->type != tokenword) return 0;
        }
        curr = curr->next;
    }
    return 1; 
}