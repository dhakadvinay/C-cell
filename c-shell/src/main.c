#include <errno.h>
#include <signal.h>
#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include "builtin.h"
#include "execute.h"
#include "jobs.h" // Add this

char shellhome[1024];
char prevdir[1024] = {0};

int main()
{
    // Register the background job reaper
    signal(SIGCHLD, sigchld);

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

        if (getline(&line, &sz, stdin) == -1)
        {
            if (feof(stdin)) {
                printf("\n");
                break;
            }
            clearerr(stdin);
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
                token *curr = toks;
                
                // Process the token list in chunks separated by ; or &
                while (curr != NULL) {
                    token *start = curr;
                    int isbg = 0;

                    // Move curr to the next delimiter
                    while (curr != NULL && curr->type != tokensemi && curr->type != tokenamp) {
                        curr = curr->next;
                    }

                    // If we found a delimiter, mark background status and sever the chunk
                    if (curr != NULL) {
                        if (curr->type == tokenamp) isbg = 1;
                        token *delim = curr;
                        curr = curr->next;
                        delim->next = NULL; 
                    }

                    if (start != NULL && start->type == tokenword)
                    {
                        int stat = 0;

                        if (strcmp(start->val, "hop") == 0)
                        {
                            token *arg = start->next;
                            if (arg == NULL) exechop("~");
                            else {
                                while (arg != NULL && arg->type == tokenword) {
                                    exechop(arg->val);
                                    arg = arg->next;
                                }
                            }
                        }
                        else if (strcmp(start->val, "reveal") == 0)
                        {
                            execreveal(start->next);
                        }
                        else if (strcmp(start->val, "peek") == 0)
                        {
                            execpeek(start->next);
                        }
                        else if (strcmp(start->val, "locate") == 0)
                        {
                            execlocate(start->next);
                        }
                        else
                        {
                            // Pass the isolated chunk and background flag to the executor
                            stat = execpipe(start, isbg);
                        }

                        // D1 Req 3: Stop executing sequence if a foreground command fails
                        if (!isbg && stat != 0) {
                            break; 
                        }
                    }
                }
            }
            freetokens(toks);
        }
    }

    free(line);
    return 0;
}