#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <time.h>
#include "snoop.h"

typedef struct scall {
    int id;
    int count;
    double time;
    int firstseen;
} scall;

// Compare function for qsort
static int cmpcall(const void *a, const void *b) {
    scall *ca = (scall *)a;
    scall *cb = (scall *)b;
    if (ca->count != cb->count) return cb->count - ca->count; // Descending count
    return ca->firstseen - cb->firstseen; // Ascending first appearance
}

// Minimal lookup table for the most common x86_64 syscalls
static char* getname(int id) {
    static char buf[32];
    switch(id) {
        case 0: return "read"; case 1: return "write"; case 2: return "open";
        case 3: return "close"; case 4: return "stat"; case 5: return "fstat";
        case 8: return "lseek"; case 9: return "mmap"; case 10: return "mprotect";
        case 11: return "munmap"; case 12: return "brk"; case 13: return "rt_sigaction";
        case 14: return "rt_sigprocmask"; case 16: return "ioctl"; case 21: return "access";
        case 35: return "nanosleep"; case 39: return "getpid"; case 57: return "fork";
        case 59: return "execve"; case 60: return "exit"; case 61: return "wait4";
        case 62: return "kill"; case 231: return "exit_group"; case 257: return "openat";
        case 262: return "newfstatat"; case 158: return "arch_prctl";
        default: 
            snprintf(buf, sizeof(buf), "syscall_%d", id);
            return buf;
    }
}

void execsnoop(token *args) {
    if (!args) {
        printf("snoop: invalid syntax\n");
        return;
    }

    int pid = -1;
    int isattach = 0;
    char *cmdargs[32] = {0};

    if (strcmp(args->val, "-p") == 0) {
        if (!args->next) {
            printf("snoop: invalid syntax\n");
            return;
        }
        pid = atoi(args->next->val);
        isattach = 1;
    } else {
        int i = 0;
        token *curr = args;
        while (curr && i < 31) {
            cmdargs[i++] = curr->val;
            curr = curr->next;
        }
    }

    if (isattach) {
        if (ptrace(PTRACE_ATTACH, pid, NULL, NULL) < 0) {
            printf("snoop: no such process\n");
            return;
        }
    } else {
        pid = fork();
        if (pid == 0) {
            ptrace(PTRACE_TRACEME, 0, NULL, NULL);
            execvp(cmdargs[0], cmdargs);
            printf("snoop: command not found\n");
            exit(1);
        }
    }

    int status;
    waitpid(pid, &status, 0); // Wait for child to stop

    scall calls[500] = {0};
    int order = 1;

    while (WIFSTOPPED(status)) {
        struct user_regs_struct regs;
        
        // Enter syscall
        ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) || WIFSIGNALED(status)) break;
        
        ptrace(PTRACE_GETREGS, pid, NULL, &regs);
        long scno = regs.orig_rax; // x86_64 syscall number
        
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);

        // Exit syscall
        ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
        waitpid(pid, &status, 0);
        
        clock_gettime(CLOCK_MONOTONIC, &end);
        
        if (scno >= 0 && scno < 500) {
            if (calls[scno].count == 0) calls[scno].firstseen = order++;
            calls[scno].id = scno;
            calls[scno].count++;
            
            double elapsed = (end.tv_sec - start.tv_sec) + 
                             (end.tv_nsec - start.tv_nsec) / 1000000000.0;
            calls[scno].time += elapsed;
        }
    }

    qsort(calls, 500, sizeof(scall), cmpcall);

    printf("syscall\t\tcalls\ttime\n");
    for (int i = 0; i < 500; i++) {
        if (calls[i].count > 0) {
            printf("%-15s %d\t%.3fs\n", getname(calls[i].id), calls[i].count, calls[i].time);
        }
    }
}