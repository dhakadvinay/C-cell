#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"

// This is where the global variable is actually created in memory
char shell_home[1024];

int main() {
    
    if (!getcwd(shell_home, sizeof(shell_home))) {
        perror("init failed");
        return 1;
    }

    char *line = NULL;
    size_t sz = 0;

    // The core REPL loop
    while (1) {
        print_prompt(); // Now called from prompt.c!

        if (getline(&line, &sz, stdin) == -1) {
            printf("\n"); // Catch Ctrl+D gracefully
            break;
        }

        Token *tokens = tokenize(line);
        if (tokens) {
            if (!validate_grammar(tokens)) {
                printf("cshell: invalid syntax\n");
            } else {
                // TODO: Command execution goes here
                printf("DEBUG: Syntax OK.\n");
            }
            free_tokens(tokens); 
        }
    }

    free(line);
    return 0;
}