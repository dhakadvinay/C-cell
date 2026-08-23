#include <pwd.h>
#include "shell.h"
#include "prompt.h"

void printprompt() {
    // getuid function is used for getting the id of the user who is calling a process
    struct passwd *pw = getpwuid(getuid()); 
    // this function looks for the account information such as username ,home directory and login shell using a numeric user id .
    const char *uname = pw ? pw->pw_name : "user"; 

    char hname[256]; 
    if (gethostname(hname, sizeof(hname)) != 0) strcpy(hname, "unknown");
    // function is used to retrieve the unique standard host name of the current local maching or processor on which the program is running 
    char cwd[1024]; 
    if (!getcwd(cwd, sizeof(cwd))) {  
        // getcwd function is used for the getting the current working directory 
        perror("getcwd failed"); 
        //perror function is used for a program will give a numerical code in return of a error so to convert that code into human readable code use perror 
        return;
    }

    size_t hlen = strlen(shellhome);// string length 

    if (strncmp(cwd, shellhome, hlen) == 0) {// to compare the two strings character by character 
        printf("<%s@%s:~%s> ", uname, hname, cwd + hlen);
    } else {
        printf("<%s@%s:%s> ", uname, hname, cwd);
    }
}