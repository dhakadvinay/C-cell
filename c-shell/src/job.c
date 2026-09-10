#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "jobs.h"

jobnode *jhead = NULL;
int jcount = 1;

void addjob(int pid, char *cmdname) {
    // a linked list for getting store all the jobs 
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
    //function for removing the jobs when they are done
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
    int stat;// store the information about how the child process terminated 
    int pid;// store the pid of the child process returned by waitpid()
    
    // WNOHANG preventing the zombie process without blocking the shell
    while ((pid = waitpid(-1, &stat, WNOHANG)) > 0) {// waitpid return a value greater then 0 when a child process terminated 
        //-1==wait for any child
        // stat == store termination infromation here in the encoded form 
        // whohang== don't block the terminal
        char name[128];
        if (remjob(pid, name)) {//remove the job from the linked list 
            if (WIFEXITED(stat)) { // decode that information and then tell what to do 
                printf("\n%s with pid %d exited normally\n", name, pid);
            } else {
                printf("\n%s with pid %d exited abnormally\n", name, pid);
            }
        }
    }
}