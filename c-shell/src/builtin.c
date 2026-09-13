#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <ctype.h>
#include "builtin.h"
#include "jobs.h"

static int timedout = 0;

static void alarmhandler(int sig) {
    timedout = 1;
}

void execactivities(token *args) {
    printactivities();
}

void execping(token *args) {
    if (!args || !args->next) {
        printf("ping: invalid syntax\n");
        return;
    }

    char *targetstr = args->val;
    char *sigstr = args->next->val;

    // Validate signal number syntax first
    for (int i = 0; sigstr[i] != '\0'; i++) {
        if (!isdigit(sigstr[i])) {
            printf("ping: invalid syntax\n");
            return;
        }
    }

    int rawnum = atoi(sigstr);
    if (rawnum < 0) {
        printf("ping: invalid syntax\n");
        return;
    }

    int actualsig = rawnum % 64;

    // updatejobs();

    if (targetstr[0] == '%') {
        int jid = atoi(targetstr + 1);
        jobnode *j = findjob(jid);
        if (!j) {
            printf("ping: no such process found\n");
            return;
        }
        kill(-j->pgid, actualsig);
        printf("Sent signal %d to %s\n", rawnum, targetstr);
    } else {
        int pid = atoi(targetstr);
        jobnode *j = findjobbypid(pid);
        if (!j) {
            printf("ping: no such process found\n");
            return;
        }
        kill(pid, actualsig);
        printf("Sent signal %d to %d\n", rawnum, pid);
    }
}

void execresume(token *args) {
    if (!args || args->val[0] != '%') {
        printf("resume: invalid syntax\n");
        return;
    }

    int jid = atoi(args->val + 1);
    updatejobs();
    jobnode *j = findjob(jid);
    if (!j) {
        printf("resume: no such job\n");
        return;
    }

    token *mode = args->next;
    if (!mode) {
        printf("resume: invalid syntax\n");
        return;
    }

    if (strcmp(mode->val, "bg") == 0) {
        kill(-j->pgid, SIGCONT);
        j->state = 0; // Running
        printf("[%d] + Running %s\n", j->jid, j->cmdline);
    } 
    else if (strcmp(mode->val, "fg") == 0) {
        int secs = 0;
        token *opt = mode->next;
        if (opt) {
            if (strcmp(opt->val, "--timeout") == 0 && opt->next) {
                secs = atoi(opt->next->val);
                if (secs <= 0) {
                    printf("resume: invalid syntax\n");
                    return;
                }
            } else {
                printf("resume: invalid syntax\n");
                return;
            }
        }

        printf("%s\n", j->cmdline);
        kill(-j->pgid, SIGCONT);
        j->state = 0;

        tcsetpgrp(STDIN_FILENO, j->pgid);

        timedout = 0;
        if (secs > 0) {
            signal(SIGALRM, alarmhandler);
            alarm(secs);
        }

        int stat;
        int pid;
        while ((pid = waitpid(-j->pgid, &stat, WUNTRACED)) > 0) {
            if (timedout) break;
            if (WIFSTOPPED(stat)) {
                j->state = 1; // Stopped
                printf("[%d] + Stopped %s\n", j->jid, j->cmdline);
                break;
            }
        }

        if (secs > 0) alarm(0);

        if (timedout) {
            kill(-j->pgid, SIGTERM);
            printf("resume: job timed out\n");
            remjob(j->pgid);
        }

        tcsetpgrp(STDIN_FILENO, shellpgid);
    } 
    else {
        printf("resume: invalid syntax\n");
    }
}