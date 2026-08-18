#include "prompt.h"
#include "shell.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

void display_prompt(void) {
    char hostname[256];
    char cwd[PATH_MAX];
    char *username = getenv("USER");

    if (!username) username = "unknown";
    if (gethostname(hostname, sizeof(hostname)) != 0) strcpy(hostname, "unknown");

    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        size_t home_len = strlen(shell_home_dir);
        // If current directory starts with the shell's home directory
        if (strncmp(cwd, shell_home_dir, home_len) == 0 && 
            (cwd[home_len] == '\0' || cwd[home_len] == '/')) {
            printf("<%s@%s:~%s> ", username, hostname, cwd + home_len);
        } else {
            printf("<%s@%s:%s> ", username, hostname, cwd);
        }
    } else {
        perror("getcwd");
    }
    fflush(stdout);
}