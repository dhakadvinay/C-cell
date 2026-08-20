#include <pwd.h>
#include "shell.h"
#include "prompt.h"

void printprompt() {
    struct passwd *pw = getpwuid(getuid()); 
    const char *uname = pw ? pw->pw_name : "user"; 

    char hname[256]; 
    if (gethostname(hname, sizeof(hname)) != 0) strcpy(hname, "unknown");

    char cwd[1024]; 
    if (!getcwd(cwd, sizeof(cwd))) {  
        perror("getcwd failed"); 
        return;
    }

    size_t hlen = strlen(shellhome);
    if (strncmp(cwd, shellhome, hlen) == 0) {
        printf("<%s@%s:~%s> ", uname, hname, cwd + hlen);
    } else {
        printf("<%s@%s:%s> ", uname, hname, cwd);
    }
}