#include <errno.h>
#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include "builtin.h"
#include "execute.h"

char shellhome[1024];
char prevdir[1024] = {0};

int main()
{
    if (!getcwd(shellhome, sizeof(shellhome)))
    {
        perror("init failed");
        return 1;
    }

    char *line = NULL;
    size_t sz = 0;

    while (1)
    {
        printprompt();

        //properly handle sigchild interuption 
        if (getline(&line, &sz, stdin) == -1)
        {
            if (feof(stdin)) {
                // to check that if a file is ended then what is the error 
                printf("\n"); // Real EOF exit cleanly
                break;
            }
            // If it was just interrupted by a dying process, clear the error and try again
            clearerr(stdin);
            // this function is used ot reset error and end of file 
            continue; 
        }

        token *toks = tokenize(line);

        if (toks)
        {
            if (!validgram(toks))
            {
                printf("cshell: invalid syntax\n");
            }
            else
            {
                
                token *trunc = toks;
                token *leftover = NULL; // Keep track of the rest so we can free it later!

                while (trunc != NULL) {
                    if (trunc->type == tokensemi || trunc->type == tokenamp) {
                        token *temp = trunc;
                        leftover = trunc->next; // Save the rest of the list
                        temp->next = NULL;      // Sever the execution list here
                        break;
                    }
                    trunc = trunc->next;
                }

                if (toks->type == tokenword)
                {
                    if (strcmp(toks->val, "hop") == 0)
                    {
                        token *arg = toks->next;
                        if (arg == NULL) exechop("~");
                        else {
                            while (arg != NULL && arg->type == tokenword) {
                                exechop(arg->val);
                                arg = arg->next;
                            }
                        }
                    }
                    else if (strcmp(toks->val, "reveal") == 0)
                    {
                        execreveal(toks->next);
                    }
                    else if (strcmp(toks->val, "peek") == 0)
                    {
                        execpeek(toks->next);
                    }
                    else if (strcmp(toks->val, "locate") == 0)
                    {
                        execlocate(toks->next);
                    }
                    else
                    {
                        execpipe(toks);
                    }
                }
                
                // If there were tokens after a ';' or '&', free them to prevent memory leaks
                if (leftover) {
                    freetokens(leftover);
                }
            }
            freetokens(toks);
        }
    }
    free(line);
    return 0;
}