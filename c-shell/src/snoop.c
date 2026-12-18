#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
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
        // Verify process exists first
        if (kill(pid, 0) < 0) {
            printf("snoop: no such process\n");
            return;
        }
    } else {
        int i = 0;
        token *curr = args;
        while (curr && i < 31) {
            cmdargs[i++] = curr->val;
            curr = curr->next;
        }
    }

    int errpipe[2];
    if (!isattach) {
        if (pipe(errpipe) < 0) return;
        fcntl(errpipe[1], F_SETFD, FD_CLOEXEC);
        pid = fork();
        if (pid < 0) {
            close(errpipe[0]); close(errpipe[1]);
            return;
        }
        if (pid == 0) {
            close(errpipe[0]);
            ptrace(PTRACE_TRACEME, 0, NULL, NULL);
            execvp(cmdargs[0], cmdargs);
            // If execvp fails:
            char *msg = "snoop: command not found\n";
            write(errpipe[1], msg, strlen(msg));
            close(errpipe[1]);
            exit(127);
        }
        close(errpipe[1]);
    } else {
        if (ptrace(PTRACE_ATTACH, pid, NULL, NULL) < 0) {
            printf("snoop: no such process\n");
            return;
        }
    }

    int status;
    waitpid(pid, &status, 0); // Wait for child stop / exit

    if (!isattach) {
        // Check if child failed execve via error pipe
        char errbuf[128];
        ssize_t r = read(errpipe[0], errbuf, sizeof(errbuf) - 1);
        close(errpipe[0]);
        if (r > 0) {
            errbuf[r] = '\0';
            printf("%s", errbuf);
            waitpid(pid, &status, 0);
            return; // Do NOT print empty summary table
        }
    }

    if (isattach) {
        if (!WIFSTOPPED(status)) waitpid(pid, &status, WUNTRACED);
    }

    if (!WIFSTOPPED(status) && !WIFEXITED(status)) {
        if (!isattach) close(errpipe[0]);
        return;
    }

    scall calls[500] = {0};
    int order = 1;

    while (!WIFEXITED(status) && !WIFSIGNALED(status)) {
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
        if (WIFEXITED(status) || WIFSIGNALED(status)) break;
        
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