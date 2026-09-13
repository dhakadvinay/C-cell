#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include "spy.h"

static void printrow(int pid, char *fdname, char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return; // Skip if we can't read it

    char *type = "REG";
    if (S_ISDIR(st.st_mode)) type = "DIR";
    else if (S_ISCHR(st.st_mode)) type = "CHR";
    else if (S_ISBLK(st.st_mode)) type = "BLK";
    else if (S_ISFIFO(st.st_mode)) type = "FIFO";
    else if (S_ISSOCK(st.st_mode)) type = "SOCK";

    printf("%d\t%s\t%s\t%s\n", pid, fdname, type, path);
}

static void doreadlink(int pid, char *fdname, char *procpath) {
    char link[1024];
    ssize_t len = readlink(procpath, link, sizeof(link) - 1);
    if (len != -1) {
        link[len] = '\0';
        printrow(pid, fdname, link);
    }
}

void execspy(token *args) {
    int pid = getpid(); // Default to shell itself

    if (args) {
        if (args->next) {
            printf("spy: invalid syntax\n");
            return;
        }
        pid = atoi(args->val);
    }

    char base[256];
    snprintf(base, sizeof(base), "/proc/%d", pid);
    if (access(base, F_OK) != 0) {
        printf("spy: no such process\n");
        return;
    }

    printf("PID\tFD\tTYPE\tPATH\n");

    // 1. CWD and TXT
    char tmppath[512];
    snprintf(tmppath, sizeof(tmppath), "%s/cwd", base);
    doreadlink(pid, "cwd", tmppath);
    
    snprintf(tmppath, sizeof(tmppath), "%s/exe", base);
    doreadlink(pid, "txt", tmppath);

    // 2. Memory mapped files (unique paths only)
    snprintf(tmppath, sizeof(tmppath), "%s/maps", base);
    FILE *f = fopen(tmppath, "r");
    if (f) {
        char line[1024];
        char seen[128][512]; // Keep track of printed maps to avoid duplicates
        int scount = 0;
        
        while (fgets(line, sizeof(line), f)) {
            char *path = strchr(line, '/');
            if (path) {
                path[strcspn(path, "\n")] = 0; // Strip newline
                int dup = 0;
                for (int i = 0; i < scount; i++) {
                    if (strcmp(seen[i], path) == 0) { dup = 1; break; }
                }
                if (!dup && scount < 128) {
                    strcpy(seen[scount++], path);
                    printrow(pid, "mem", path);
                }
            }
        }
        fclose(f);
    }

    // 3. Numeric File Descriptors
    snprintf(tmppath, sizeof(tmppath), "%s/fd", base);
    DIR *d = opendir(tmppath);
    if (d) {
        struct dirent *dir;
        while ((dir = readdir(d)) != NULL) {
            if (dir->d_name[0] == '.') continue;
            char fdpath[1024];
            snprintf(fdpath, sizeof(fdpath), "%s/%s", tmppath, dir->d_name);
            doreadlink(pid, dir->d_name, fdpath);
        }
        closedir(d);
    }
}