#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "jobs.h"

jobnode *jhead = NULL;
int jcount = 1;

void addjob(int pid, char *cmdname) {
    jobnode *nj = malloc(sizeof(jobnode));
    nj->jid = jcount++;
    nj->pid = pid;
    strncpy(nj->cmd, cmdname, 127);
    nj->cmd[127] = '\0'; // Safety null termination
    nj->next = jhead;
    jhead = nj;
    
    // Print required background format
    printf("[%d] %d\n", nj->jid, nj->pid);
}

int remjob(int pid, char *namebuf) {
    jobnode *curr = jhead;
    jobnode *prev = NULL;

    while (curr != NULL) {
        if (curr->pid == pid) {
            strcpy(namebuf, curr->cmd);
            if (prev == NULL) jhead = curr->next;
            else prev->next = curr->next;
            free(curr);
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

void sigchld(int sig) {
    int stat;
    int pid;
    
    // WNOHANG reaps the process without blocking the shell
    while ((pid = waitpid(-1, &stat, WNOHANG)) > 0) {
        char name[128];
        if (remjob(pid, name)) {
            if (WIFEXITED(stat)) {
                printf("\n%s with pid %d exited normally\n", name, pid);
            } else {
                printf("\n%s with pid %d exited abnormally\n", name, pid);
            }
        }
    }
}