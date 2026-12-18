#ifndef JOBS_H
#define JOBS_H

#include <signal.h> 

typedef struct procnode {
    int pid;
    char cmd[128];
    int status_to_print; 
    struct procnode *next;
} procnode;

typedef struct jobnode {
    int jid;
    int pgid;
    char cmdline[256];
    int state; 
    int isbg;  
    procnode *procs;
    struct jobnode *next;
} jobnode;

extern jobnode *jhead;
extern int jcount;
extern int shellpgid;
extern volatile sig_atomic_t shell_is_running_fg; 

jobnode *addjob(int pgid, char *cmdline, int isbg);
void addproc(int pgid, int pid, char *cmd);
int remjob(int pgid);
jobnode *findjob(int jid);
jobnode *findjobbypgid(int pgid);
jobnode *findjobbypid(int pid);
void updatejobs(void);
void printactivities(void);
void cleanupjobs(void);
void sigchld(int sig);
void check_bg_jobs(int reprompt);

#endif