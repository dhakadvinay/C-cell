#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "shell.h"
#include "execute.h"
#include "jobs.h" 

char* resolvepath(char *cmd) {
    if (strchr(cmd, '/') != NULL) {//check if there is a this sign present int the string 
        if (access(cmd, X_OK) == 0) // check whether a file exists and is executable 
        return strdup(cmd);// return the string dynammically allocated to the caller function 
        return NULL;// if it's not executable then return null 
    }

    int force = 0;// flag for the %
    char *acmd = cmd;// pointing to the same varible cmd 

    if (cmd[0] == '%') {// handling if the command starts form the %
        force = 1;
        acmd = cmd + 1; // then acmd will be by removing the % sign 
    }

    if (!force) {// if there was not % then check the current directory 
        char cwdpath[1024];
        char cwd[512];
        if (getcwd(cwd, sizeof(cwd))) {// it's get the current working directory 
            snprintf(cwdpath, sizeof(cwdpath), "%s/%s", cwd, acmd);// writes a fromatted string into a character array buffer 
            if (access(cwdpath, X_OK) == 0) return strdup(cwdpath);// check weather the file exist and its is executable and dynamically copy the string 
        }
    }

    char *pathenv = getenv("PATH");// if the file is not in the current working directory then get it throught path 
    if (pathenv) {
        char *pathcpy = strdup(pathenv);// make a copy of the path 
        char *dir = strtok(pathcpy, ":");// it modify the path by spliting it 
        char fpath[1024];

        while (dir != NULL) {
            snprintf(fpath, sizeof(fpath), "%s/%s", dir, acmd);
            if (access(fpath, X_OK) == 0) {
                free(pathcpy);
                return strdup(fpath);
            }
            dir = strtok(NULL, ":");
        }
        free(pathcpy);
    }
    return NULL; 
}

int execpipe(token *start, int isbg) {// function responsible for executing command entered into your shell 
    if (!start) return 0;// include pipes , input redirectio and background 

    cmdstage stages[16];
    int scount = 0;
    memset(&stages[0], 0, sizeof(cmdstage));

    // 1. Parse tokens into Pipeline Stages
    token *curr = start;
    while (curr != NULL) {
        cmdstage *cmd = &stages[scount];
        
        if (curr->type == tokenpipe) {
            scount++;
            memset(&stages[scount], 0, sizeof(cmdstage));
        } 
        else if (curr->type == tokenlt && curr->next) {
            cmd->infiles[cmd->inc++] = curr->next->val;
            curr = curr->next;
        } 
        else if (curr->type == tokengt && curr->next) {
            cmd->append[cmd->outc] = 0;
            cmd->outfiles[cmd->outc++] = curr->next->val;
            curr = curr->next;
        } 
        else if (curr->type == tokengtgt && curr->next) {
            cmd->append[cmd->outc] = 1;
            cmd->outfiles[cmd->outc++] = curr->next->val;
            curr = curr->next;
        } 
        else if (curr->type == tokenword) {
            cmd->argv[cmd->argc++] = curr->val;
        }
        curr = curr->next;
    }
    scount++; 

    // 2. Execute the Pipeline
    int prevpfd = -1;
    int firstpid = -1;
    int failed = 0;
    
    for (int i = 0; i < scount; i++) {
        cmdstage *cmd = &stages[i];
        if (cmd->argc == 0) continue; 

        cmd->argv[cmd->argc] = NULL;
        char *epath = resolvepath(cmd->argv[0]);
        if (!epath) {
            printf("cshell: command not found (%s)\n", cmd->argv[0]);
            failed = 1;
            break; // Stop pipeline execution if command is invalid
        }

        int pfd[2];
        if (i < scount - 1) pipe(pfd); 

        pid_t pid = fork();
        
        if (pid == 0) {
            // --- CHILD PROCESS ---
            
            // Connect Pipes
            if (prevpfd != -1) {
                dup2(prevpfd, STDIN_FILENO); 
                close(prevpfd);
            }
            if (i < scount - 1) {
                dup2(pfd[1], STDOUT_FILENO); 
                close(pfd[0]);
                close(pfd[1]);
            }

            // Multiple Input Redirection (Continuous Stream via Temp File)
            if (cmd->inc == 1) {
                int fd = open(cmd->infiles[0], O_RDONLY);
                if (fd < 0) { printf("cshell: no such file or directory\n"); exit(1); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            } else if (cmd->inc > 1) {
                char tpl[] = "/tmp/csh_XXXXXX";
                int tfd = mkstemp(tpl);
                unlink(tpl); 
                for (int j = 0; j < cmd->inc; j++) {
                    int f = open(cmd->infiles[j], O_RDONLY);
                    if (f < 0) { printf("cshell: no such file or directory\n"); exit(1); }
                    char buf[4096]; int r;
                    while((r = read(f, buf, sizeof(buf))) > 0) write(tfd, buf, r);
                    close(f);
                }
                lseek(tfd, 0, SEEK_SET);
                dup2(tfd, STDIN_FILENO);
                close(tfd);
            }

            // Multiple Output Redirection (Tee Broadcast)
            if (cmd->outc == 1) {
                int flags = O_WRONLY | O_CREAT | (cmd->append[0] ? O_APPEND : O_TRUNC);
                int fd = open(cmd->outfiles[0], flags, 0644);
                if (fd < 0) { printf("cshell: unable to create file for writing\n"); exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            } else if (cmd->outc > 1) {
                int ofds[MAX_FILES];
                for(int j = 0; j < cmd->outc; j++) {
                    int flags = O_WRONLY | O_CREAT | (cmd->append[j] ? O_APPEND : O_TRUNC);
                    ofds[j] = open(cmd->outfiles[j], flags, 0644);
                    if (ofds[j] < 0) { printf("cshell: unable to create file for writing\n"); exit(1); }
                }
                
                int teepipe[2];
                pipe(teepipe);
                
                if (fork() == 0) { // Grandchild process
                    close(teepipe[1]);
                    char buf[4096]; int r;
                    while((r = read(teepipe[0], buf, sizeof(buf))) > 0) {
                        for(int j = 0; j < cmd->outc; j++) write(ofds[j], buf, r);
                    }
                    exit(0);
                }
                
                for(int j = 0; j < cmd->outc; j++) close(ofds[j]);
                dup2(teepipe[1], STDOUT_FILENO);
                close(teepipe[0]);
                close(teepipe[1]);
            }

            // Execute the resolved path
            execv(epath, cmd->argv);
            perror("execv failed");
            exit(1);
        }

        // --- PARENT PROCESS ---
        if (firstpid == -1) firstpid = pid; // Capture the first command's PID for the job list

        if (prevpfd != -1) close(prevpfd); 
        if (i < scount - 1) {
            close(pfd[1]); 
            prevpfd = pfd[0]; 
        }
        free(epath);
    }

    // If a command wasn't found, return failure for D1 reqs
    if (failed) return 1;

    if (isbg) {
        // D2 Background Logic: Don't wait, add to tracker immediately
        char cmdname[128] = {0};
        if (stages[0].argc > 0) strncpy(cmdname, stages[0].argv[0], 127);
        addjob(firstpid, cmdname); 
    } else {
        // D1 Sequential Logic: Wait for the pipeline to finish
        for (int i = 0; i < scount; i++) {
            wait(NULL);
        }
    }
    
    return 0; // Success
}