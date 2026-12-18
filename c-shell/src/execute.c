#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "shell.h"
#include "prompt.h"
#include "lexer.h"
#include "parser.h"
#include "builtin.h"
#include "execute.h"
#include "jobs.h"
#include "spy.h"
#include "snoop.h"

char *resolvepath(char *cmd)
{
    if (strchr(cmd, '/') != NULL)
    {
        if (access(cmd, X_OK) == 0)
            return strdup(cmd);
        return NULL;
    }

    int force = 0;
    char *acmd = cmd;
    if (cmd[0] == '%')
    {
        force = 1;
        acmd = cmd + 1;
    }

    if (!force)
    {
        char cwdpath[1024];
        char cwd[512];
        if (getcwd(cwd, sizeof(cwd)))
        {
            snprintf(cwdpath, sizeof(cwdpath), "%s/%s", cwd, acmd);
            if (access(cwdpath, X_OK) == 0)
                return strdup(cwdpath);
        }
    }

    char *pathenv = getenv("PATH");
    if (pathenv)
    {
        char *pathcpy = strdup(pathenv);
        char *dir = strtok(pathcpy, ":");
        char fpath[1024];
        while (dir != NULL)
        {
            snprintf(fpath, sizeof(fpath), "%s/%s", dir, acmd);
            if (access(fpath, X_OK) == 0)
            {
                free(pathcpy);
                return strdup(fpath);
            }
            dir = strtok(NULL, ":");
        }
        free(pathcpy);
    }
    return NULL;
}

int execpipe(token *start, int isbg)
{
    if (!start)
        return 0;

    cmdstage stages[16];
    int scount = 0;
    memset(&stages[0], 0, sizeof(cmdstage));

    char fullcmd[256] = {0};
    token *tcurr = start;
    while (tcurr)
    {
        strcat(fullcmd, tcurr->val);
        if (tcurr->next)
            strcat(fullcmd, " ");
        tcurr = tcurr->next;
    }

    token *curr = start;
    while (curr != NULL)
    {
        cmdstage *cmd = &stages[scount];
        if (curr->type == tokenpipe)
        {
            scount++;
            memset(&stages[scount], 0, sizeof(cmdstage));
        }
        else if (curr->type == tokenlt && curr->next)
        {
            cmd->infiles[cmd->inc++] = curr->next->val;
            curr = curr->next;
        }
        else if (curr->type == tokengt && curr->next)
        {
            cmd->append[cmd->outc] = 0;
            cmd->outfiles[cmd->outc++] = curr->next->val;
            curr = curr->next;
        }
        else if (curr->type == tokengtgt && curr->next)
        {
            cmd->append[cmd->outc] = 1;
            cmd->outfiles[cmd->outc++] = curr->next->val;
            curr = curr->next;
        }
        else if (curr->type == tokenword)
        {
            cmd->argv[cmd->argc++] = curr->val;
        }
        curr = curr->next;
    }
    scount++;

    int prevpfd = -1;
    int firstpid = -1;
    int failed = 0;
    int pids[16];

    sigset_t mask, prev_mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigprocmask(SIG_BLOCK, &mask, &prev_mask);

    for (int i = 0; i < scount; i++)
    {
        cmdstage *cmd = &stages[i];
        if (cmd->argc == 0)
            continue;

        cmd->argv[cmd->argc] = NULL;
        char *cmdname = cmd->argv[0];
        if (cmdname[0] == '%')
            cmdname++;

        char *epath = resolvepath(cmd->argv[0]);
        if (!epath)
        {
            printf("cshell: command not found (%s)\n", cmdname);
            failed = 1;
            break;
        }

        int pfd[2];
        if (i < scount - 1)
            pipe(pfd);

        pid_t pid = fork();

        if (pid == 0)
        {
            sigprocmask(SIG_SETMASK, &prev_mask, NULL);

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);

            if (firstpid == -1)
                setpgid(0, 0);
            else
                setpgid(0, firstpid);

            if (prevpfd != -1)
            {
                dup2(prevpfd, STDIN_FILENO);
                close(prevpfd);
            }
            if (i < scount - 1)
            {
                dup2(pfd[1], STDOUT_FILENO);
                close(pfd[0]);
                close(pfd[1]);
            }

            if (cmd->inc == 1)
            {
                int fd = open(cmd->infiles[0], O_RDONLY);
                if (fd < 0)
                {
                    printf("cshell: no such file or directory\n");
                    exit(1);
                }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            else if (cmd->inc > 1)
            {
                char tpl[] = "/tmp/csh_XXXXXX";
                int tfd = mkstemp(tpl);
                unlink(tpl);
                for (int j = 0; j < cmd->inc; j++)
                {
                    int f = open(cmd->infiles[j], O_RDONLY);
                    if (f < 0)
                    {
                        printf("cshell: no such file or directory\n");
                        exit(1);
                    }
                    char buf[4096];
                    int r;
                    while ((r = read(f, buf, sizeof(buf))) > 0)
                        write(tfd, buf, r);
                    close(f);
                }
                lseek(tfd, 0, SEEK_SET);
                dup2(tfd, STDIN_FILENO);
                close(tfd);
            }

            if (cmd->outc == 1)
            {
                int flags = O_WRONLY | O_CREAT | (cmd->append[0] ? O_APPEND : O_TRUNC);
                int fd = open(cmd->outfiles[0], flags, 0644);
                if (fd < 0)
                {
                    printf("cshell: unable to create file for writing\n");
                    exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            else if (cmd->outc > 1)
            {
                int ofds[MAX_FILES];
                for (int j = 0; j < cmd->outc; j++)
                {
                    int flags = O_WRONLY | O_CREAT | (cmd->append[j] ? O_APPEND : O_TRUNC);
                    ofds[j] = open(cmd->outfiles[j], flags, 0644);
                    if (ofds[j] < 0)
                    {
                        printf("cshell: unable to create file for writing\n");
                        exit(1);
                    }
                }
                int teepipe[2];
                pipe(teepipe);
                if (fork() == 0)
                {
                    close(teepipe[1]);
                    char buf[4096];
                    int r;
                    while ((r = read(teepipe[0], buf, sizeof(buf))) > 0)
                    {
                        for (int j = 0; j < cmd->outc; j++)
                            write(ofds[j], buf, r);
                    }
                    exit(0);
                }
                for (int j = 0; j < cmd->outc; j++)
                    close(ofds[j]);
                dup2(teepipe[1], STDOUT_FILENO);
                close(teepipe[0]);
                close(teepipe[1]);
            }

            execv(epath, cmd->argv);
            perror("execv failed");
            exit(1);
        }

        pids[i] = pid;
        if (firstpid == -1)
            firstpid = pid;
        setpgid(pid, firstpid);

        if (prevpfd != -1)
            close(prevpfd);
        if (i < scount - 1)
        {
            close(pfd[1]);
            prevpfd = pfd[0];
        }

        free(epath);
    }

    if (failed)
    {
        sigprocmask(SIG_SETMASK, &prev_mask, NULL);
        return 1;
    }

    jobnode *j = addjob(firstpid, fullcmd, isbg);
    for (int i = 0; i < scount; i++)
    {
        if (stages[i].argc > 0)
        {
            addproc(firstpid, pids[i], stages[i].argv[0]);
        }
    }

    // THE FRIEND'S TRICK: Lock the signal handler out if we are running in the foreground
    if (!isbg)
        shell_is_running_fg = 1;

    // Unblock SIGCHLD!
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);

    if (!isbg)
    {
        tcsetpgrp(STDIN_FILENO, firstpid);

        int stat;
        for (int i = 0; i < scount; i++)
        {
            pid_t wpid;
            do
            {
                wpid = waitpid(pids[i], &stat, WUNTRACED);
            } while (wpid == -1 && errno == EINTR);

            if (wpid > 0 && j != NULL)
            {
                if (WIFSTOPPED(stat))
                    j->state = 1;
                else if (WIFSIGNALED(stat))
                    j->state = 2;
                else if (WIFEXITED(stat))
                    j->state = 3;
            }
        }

        if (j != NULL && j->state == 1)
        {
            printf("\n[%d] + Stopped %s\n", j->jid, j->cmdline);
        }
        else
        {
            if (j != NULL && j->state == 2)
                printf("\n");
            remjob(firstpid);
        }

        tcsetpgrp(STDIN_FILENO, shellpgid);

        // Foreground process is completely done. Tell the signal handler it can run again.
        shell_is_running_fg = 0;

        // Manually clean up any background processes that died while we were waiting!
        // reprompt=0: the main loop draws the next prompt after we return.
        check_bg_jobs(0);
    }

    return 0;
}