#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include "jobs.h"
#include "prompt.h"

jobnode *jhead = NULL;
int jcount = 1;
int shellpgid = 0;
volatile sig_atomic_t shell_is_running_fg = 0; // 1 if foreground job is active, 0 if idle

jobnode *addjob(int pgid, char *cmdline, int isbg) {
    jobnode *nj = malloc(sizeof(jobnode));
    nj->jid = jcount++;
    nj->pgid = pgid;
    strncpy(nj->cmdline, cmdline, 255);
    nj->cmdline[255] = '\0';
    nj->state = 0; 
    nj->isbg = isbg;
    nj->procs = NULL;
    nj->next = NULL;

    if (jhead == NULL) {
        jhead = nj;
    } else {
        jobnode *curr = jhead;
        while (curr->next != NULL) curr = curr->next;
        curr->next = nj;
    }

    if (isbg) {
        printf("[%d] %d\n", nj->jid, nj->pgid);
        fflush(stdout); 
    }
    return nj;
}

void addproc(int pgid, int pid, char *cmd) {
    jobnode *j = findjobbypgid(pgid);
    if (!j) return;

    procnode *np = malloc(sizeof(procnode));
    np->pid = pid;
    strncpy(np->cmd, cmd, 127);
    np->cmd[127] = '\0';
    np->status_to_print = 0;
    np->next = NULL;

    if (j->procs == NULL) j->procs = np;
    else {
        procnode *curr = j->procs;
        while (curr->next != NULL) curr = curr->next;
        curr->next = np;
    }
}

int remjob(int pgid) {
    jobnode *curr = jhead;
    jobnode *prev = NULL;

    while (curr != NULL) {
        if (curr->pgid == pgid) {
            if (prev == NULL) jhead = curr->next;
            else prev->next = curr->next;

            procnode *p = curr->procs;
            while (p != NULL) {
                procnode *ptmp = p;
                p = p->next;
                free(ptmp);
            }
            free(curr);
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

jobnode *findjob(int jid) {
    jobnode *curr = jhead;
    while (curr != NULL) {
        if (curr->jid == jid) return curr;
        curr = curr->next;
    }
    return NULL;
}

jobnode *findjobbypgid(int pgid) {
    jobnode *curr = jhead;
    while (curr != NULL) {
        if (curr->pgid == pgid) return curr;
        curr = curr->next;
    }
    return NULL;
}

jobnode *findjobbypid(int pid) {
    jobnode *curr = jhead;
    while (curr != NULL) {
        procnode *p = curr->procs;
        while (p != NULL) {
            if (p->pid == pid) return curr;
            p = p->next;
        }
        curr = curr->next;
    }
    return NULL;
}

static int getprocstate(int pid) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    FILE *f = fopen(path, "r");
    if (!f) return -1; 

    char line[1024];
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        return -1;
    }
    fclose(f);

    char *s1 = strchr(line, '(');
    char *s2 = strrchr(line, ')');
    if (s1 && s2 && *(s2 + 1) == ' ') {
        char state = *(s2 + 2);
        if (state == 'T' || state == 't') return 1; 
        if (state == 'Z') return -1; 
        return 0; 
    }
    return -1;
}

void updatejobs(void) {
    jobnode *jcurr = jhead;
    jobnode *jprev = NULL;

    while (jcurr != NULL) {
        procnode *pcurr = jcurr->procs;
        procnode *pprev = NULL;
        int anystopped = 0;
        int anyalive = 0;

        while (pcurr != NULL) {
            int st = getprocstate(pcurr->pid);
            if (st == -1) {
                // NEVER delete a background job until its message is fully printed!
                if (jcurr->isbg && pcurr->status_to_print < 3) {
                    anyalive = 1; 
                    pprev = pcurr;
                    pcurr = pcurr->next;
                    continue;
                }
                procnode *ptmp = pcurr;
                if (pprev == NULL) jcurr->procs = pcurr->next;
                else pprev->next = pcurr->next;
                pcurr = pcurr->next;
                free(ptmp);
                continue;
            } else if (st == 1) {
                anystopped = 1;
                anyalive = 1;
            } else {
                anyalive = 1;
            }
            pprev = pcurr;
            pcurr = pcurr->next;
        }

        if (!anyalive) {
            jobnode *jtmp = jcurr;
            if (jprev == NULL) jhead = jcurr->next;
            else jprev->next = jcurr->next;
            jcurr = jcurr->next;
            free(jtmp);
            continue;
        }

        jcurr->state = anystopped ? 1 : 0;
        jprev = jcurr;
        jcurr = jcurr->next;
    }
}

void printactivities(void) {
    updatejobs();
    jobnode *curr = jhead;
    while (curr != NULL) {
        printf("[%d] pgid %d\n", curr->jid, curr->pgid);
        procnode *p = curr->procs;
        while (p != NULL) {
            int st = getprocstate(p->pid);
            char *ststr = (st == 1) ? "Stopped" : "Running";
            printf("  %d %s %s\n", p->pid, p->cmd, ststr);
            p = p->next;
        }
        curr = curr->next;
    }
}

void cleanupjobs(void) {
    jobnode *curr = jhead;
    while (curr != NULL) {
        kill(-curr->pgid, SIGHUP);
        curr = curr->next;
    }
}

void check_bg_jobs(int reprompt) {
    int stat;
    pid_t pid;
    int printed = 0;            // did we report at least one completion?
    jobnode *j = jhead;
    
    // Explicitly check only known background processes
    while (j != NULL) {
        if (j->isbg) {
            procnode *p = j->procs;
            while (p != NULL) {
                if (p->status_to_print < 3) {
                    pid = waitpid(p->pid, &stat, WNOHANG | WUNTRACED);
                    if (pid > 0) {
                        if (WIFEXITED(stat)) {
                            printf("\n%s with pid %d exited normally\n", p->cmd, pid);
                            p->status_to_print = 3;
                            printed = 1;
                        } else if (WIFSIGNALED(stat)) {
                            printf("\n%s with pid %d exited abnormally\n", p->cmd, pid);
                            p->status_to_print = 3;
                            printed = 1;
                        }
                        fflush(stdout);
                    }
                }
                p = p->next;
            }
        }
        j = j->next;
    }

    // If we reported a completion while the shell was sitting idle at the
    // prompt (reprompt == 1, i.e. called from the SIGCHLD handler), the last
    // prompt is now buried above the messages. Redraw it so the shell does
    // not look frozen. In the foreground path (reprompt == 0) the main loop
    // draws the next prompt itself, so we skip it there to avoid a double prompt.
    if (reprompt && printed) {
        printprompt();
        fflush(stdout);
    }
}

void sigchld(int sig) {
    int saved_errno = errno;
    
    // THE FRIEND'S TRICK: If a foreground process is running, do NOTHING here!
    // We will let the foreground process finish, and check_bg_jobs() will reap the background jobs afterward.
    if (!shell_is_running_fg) {
        check_bg_jobs(1);
    }
    
    errno = saved_errno;
}