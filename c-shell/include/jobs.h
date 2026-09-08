#ifndef JOBS_H
#define JOBS_H

typedef struct jobnode {
    int jid;
    int pid;
    char cmd[128];
    struct jobnode *next;
} jobnode;

void addjob(int pid, char *cmdname);
int remjob(int pid, char *namebuf);
void sigchld(int sig);

#endif