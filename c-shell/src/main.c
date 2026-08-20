#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include "builtin.h" 

char shellhome[1024];
char prevdir[1024] = {0}; 

int main() {
    if (!getcwd(shellhome, sizeof(shellhome))) {
        perror("init failed");
        return 1;
    }

    char *line = NULL;
    size_t sz = 0;

    while (1) {
        printprompt();

        if (getline(&line, &sz, stdin) == -1) {
            printf("\n");
            break;
        }

        token *toks = tokenize(line);
        
        if (toks) {
            if (!validgram(toks)) {
                printf("cshell: invalid syntax\n");
            } else {
                if (toks->type == tokenword) {
                    if (strcmp(toks->val, "hop") == 0) {
                        token *arg = toks->next;
                        if (arg == NULL) {
                            exechop("~");
                        } else {
                            while (arg != NULL && arg->type == tokenword) {
                                exechop(arg->val);
                                arg = arg->next;
                            }
                        }
                    } else if (strcmp(toks->val, "reveal") == 0) {
                        execreveal(toks->next);
                    } else if (strcmp(toks->val, "peek") == 0) {
                        execpeek(toks->next);
                    } else {
                        printf("cshell: command not found (%s)\n", toks->val);
                    }
                }
            }
            freetokens(toks); 
        }
    }

    free(line);
    return 0;
}