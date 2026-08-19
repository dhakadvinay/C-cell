#include <pwd.h>
#include "shell.h"
#include "prompt.h"

void print_prompt() {

    struct passwd *pw = getpwuid(getuid());//-> vinay dhakad 
    const char *uname = pw ? pw->pw_name : "user";//just a check

    char hname[256];//why we need to hold the hostname ??//-> ubuntu/fedora/window
    if (gethostname(hname, sizeof(hname)) != 0) strcpy(hname, "unknown");

    char cwd[1024];//wait for the size to be 1024 if it exceeds then give error 
    if (!getcwd(cwd, sizeof(cwd))) { // why there is a need for giving the error for size greater then 1024
        perror("getcwd failed");// when there is a error the machine return a code to show a human written message to this we need the perror function 
        return;
    }

    // Path replacement magic: if we are inside shell_home, swap the prefix for '~'
    size_t home_len = strlen(shell_home);
    if (strncmp(cwd, shell_home, home_len) == 0) {
        printf("<%s@%s:~%s> ", uname, hname, cwd + home_len);
    } else {
        printf("<%s@%s:%s> ", uname, hname, cwd);
    }
}