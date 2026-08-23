#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "shell.h"
#include "execute.h"

char* resolvepath(char *cmd) {
    if (strchr(cmd, '/') != NULL) {
        // to find the first occurrence of a specific character 
        if (access(cmd, X_OK) == 0) return strdup(cmd);
        //used to check the existence of the file if it exist or not 
        return NULL;
    }

    int force = 0;
    char *acmd = cmd;
    // it directly search the path ignore the current directory 

    if (cmd[0] == '%') {
        force = 1;
        acmd = cmd + 1; 
    }

    //if the first character is the "%"
    if (!force) {
        char cwdpath[1024];
        char cwd[512];
        if (getcwd(cwd, sizeof(cwd))) {
            snprintf(cwdpath, sizeof(cwdpath), "%s/%s", cwd, acmd);
            //used to format and store a string into a specific memory buffer while preventing buffer overflows
            if (access(cwdpath, X_OK) == 0) return strdup
            (cwdpath);
            // access function checks that the file exist and strdup fuction is used for create a duplicate copy of an existing string 
        }
    }

    char *pathenv = getenv("PATH");
    //getenv function in c is used to reterive the value of an enviroment variable from the host operating system 
    if (pathenv) {
        char *pathcpy = strdup(pathenv);
        //make a copy of pathenv varible 
        char *dir = strtok(pathcpy, ":");
        // To split a string into smaller pieces ,know as tokens based on specified delimiter character 
        char fpath[1024];

        while (dir != NULL) {
            snprintf(fpath, sizeof(fpath), "%s/%s", dir, acmd);
            //used to store a string into a specific memory buffer while preventing buffer overflow 
            if (access(fpath, X_OK) == 0) {
                // checks if fpath file exists or not 
                free(pathcpy);
                return strdup(fpath);
            }
            dir = strtok(NULL, ":");
        }
        free(pathcpy);
    }
    return NULL; 
}


void execpipe(token *start) {

    if (!start) return;

    cmdstage stages[64];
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
    int prev_pfd = -1;
    
    for (int i = 0; i < scount; i++) {
        cmdstage *cmd = &stages[i];
        if (cmd->argc == 0) continue; 

        int pfd[2];
        if (i < scount - 1) pipe(pfd); 

        pid_t pid = fork();
        
        if (pid == 0) {
            // Connect Pipes
            if (prev_pfd != -1) {
                dup2(prev_pfd, STDIN_FILENO); 
                close(prev_pfd);
            }
            if (i < scount - 1) {
                dup2(pfd[1], STDOUT_FILENO); 
                close(pfd[0]);
                close(pfd[1]);
            }

            // C2: Multiple Input Redirection (Continuous Stream via Temp File)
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

            // C3: Multiple Output Redirection (Tee Broadcast)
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
            cmd->argv[cmd->argc] = NULL;
            char *epath = resolvepath(cmd->argv[0]);
            if (!epath) {
                printf("cshell: command not found (%s)\n", cmd->argv[0]);
                exit(1); 
            }
            execv(epath, cmd->argv);
            perror("execv failed");
            exit(1);
        }

        if (prev_pfd != -1) close(prev_pfd); 
        if (i < scount - 1) {
            close(pfd[1]); // Ensure the write end is closed so `sort` gets an EOF!
            prev_pfd = pfd[0]; 
        }
    }

    // Wait for the entire pipeline to finish
    for (int i = 0; i < scount; i++) {
        wait(NULL);
    }
}