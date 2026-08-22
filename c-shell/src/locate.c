#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "shell.h"
#include "builtin.h"

void execlocate(token *args) {
    if (args == NULL || args->type != tokenword) {
        printf("locate: invalid syntax\n");
        return;
    }

    while (args != NULL && args->type == tokenword) {
        char *fname = args->val;
        int found = 0;
        struct stat st;

        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd))) {
            char cpath[2048];
            snprintf(cpath, sizeof(cpath), "%s/%s", cwd, fname);
            
            if (access(cpath, X_OK) == 0 && stat(cpath, &st) == 0 && S_ISREG(st.st_mode)) {
                printf("%s\n", cpath);
                found = 1;
            }
        }

        char *penv = getenv("PATH");
        if (penv) {
            char *pcpy = strdup(penv);
            char *dir = strtok(pcpy, ":");
            
            while (dir != NULL) {
                char fpath[2048];
                snprintf(fpath, sizeof(fpath), "%s/%s", dir, fname);
                
                if (access(fpath, X_OK) == 0 && stat(fpath, &st) == 0 && S_ISREG(st.st_mode)) {
                    printf("%s\n", fpath);
                    found = 1;
                }
                dir = strtok(NULL, ":");
            }
            free(pcpy);
        }

        if (!found) {
            printf("locate: command not found (%s)\n", fname);
        }

        args = args->next;
    }
}