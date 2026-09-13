#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include "builtin.h"
#include "execute.h"
#include "jobs.h"
#include "spy.h"
#include "snoop.h"

char shellhome[1024];
char prevdir[1024] = {0};

void siginthandler(int sig)
{
    printf("\n"); // Just print a newline so the prompt doesn't look messy
}

void sigtstphandler(int sig)
{
    printf("\n");
}

int main()
{
    shellpgid = getpid();
    setpgid(shellpgid, shellpgid);
    tcsetpgrp(STDIN_FILENO, shellpgid);

    // Ignore default terminal signals
    // Install dummy handlers to interrupt getline and redraw the prompt
    signal(SIGINT, siginthandler);
    signal(SIGTSTP, sigtstphandler);

    // These must remain ignored so the shell doesn't freeze when claiming the terminal
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);

    signal(SIGCHLD, sigchld);

    if (!getcwd(shellhome, sizeof(shellhome)))
    {
        perror("init failed");
        return 1;
    }

    char *line = NULL;
    size_t sz = 0;
    int ctrlcount = 0;

    while (1)
    {
        printprompt();

        if (getline(&line, &sz, stdin) == -1)
        {
            if (feof(stdin))
            {
                updatejobs();
                int hasstopped = 0;
                jobnode *j = jhead;
                while (j)
                {
                    if (j->state == 1)
                    {
                        hasstopped = 1;
                        break;
                    }
                    j = j->next;
                }

                if (hasstopped && ctrlcount == 0)
                {
                    printf("\ncshell: there are stopped jobs\n");
                    ctrlcount = 1;
                    clearerr(stdin);
                    continue;
                }
                else
                {
                    printf("\n");
                    cleanupjobs();
                    break;
                }
            }
            clearerr(stdin);
            continue;
        }

        ctrlcount = 0; // Reset Ctrl-D sequence counter on input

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

                while (curr != NULL)
                {
                    token *start = curr;
                    int isbg = 0;

                    while (curr != NULL && curr->type != tokensemi && curr->type != tokenamp)
                    {
                        curr = curr->next;
                    }

                    if (curr != NULL)
                    {
                        if (curr->type == tokenamp)
                            isbg = 1;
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
                            if (arg == NULL)
                                exechop("~");
                            else
                            {
                                while (arg != NULL && arg->type == tokenword)
                                {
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
                        else if (strcmp(start->val, "activities") == 0)
                        {
                            execactivities(start->next);
                        }
                        else if (strcmp(start->val, "ping") == 0)
                        {
                            execping(start->next);
                        }
                        else if (strcmp(start->val, "resume") == 0)
                        {
                            execresume(start->next);
                        }
                        else if (strcmp(start->val, "spy") == 0)
                        {
                            execspy(start->next);
                        }
                        else if (strcmp(start->val, "snoop") == 0)
                        {
                            execsnoop(start->next);
                        }
                        else
                        {
                            stat = execpipe(start, isbg);
                        }

                        if (!isbg && stat != 0)
                        {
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