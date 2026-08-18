#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

char shell_home_dir[PATH_MAX];

int main() {
    if (getcwd(shell_home_dir, sizeof(shell_home_dir)) == NULL) {
        perror("Initial getcwd failed");
        return 1;
    }

    char *line = NULL;
    size_t len = 0;
    ssize_t read;

    while (1) {
        display_prompt();

        read = getline(&line, &len, stdin);

        // EOF handling (Ctrl+D)
        if (read == -1) { 
            printf("\n");
            break;
        }

        // Strip trailing newline
        if (read > 0 && line[read - 1] == '\n') {
            line[read - 1] = '\0';
        }

        Token *tokens = tokenize_input(line);
        
        if (tokens != NULL) {
            if (validate_grammar(tokens)) {
                // Future Implementation: Execute the AST/Linked List here
            }
            free_tokens(tokens);
        }
    }

    free(line);
    return 0;
}