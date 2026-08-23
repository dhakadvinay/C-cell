#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "shell.h"
#include "builtin.h"

void peeknorm(const char *buf, size_t len, int shownums, int *lcount)
{
    size_t i = 0;
    while (i < len)
    {
        size_t start = i;
        while (i < len && buf[i] != '\n')
            i++;
        size_t llen = i - start;

        if (llen > 0)
        {
            if (shownums)
                printf("%d ", (*lcount)++);
            fwrite(buf + start, 1, llen, stdout);
            printf("\n");
        }
        else
        {
            if (i < len && buf[i] == '\n')
                printf("\n");
        }
        if (i < len && buf[i] == '\n')
            i++;
    }
}

void peekrev(const char *buf, size_t len, int shownums, int *lcount)
{
    if (len == 0)
        return;

    int lines = 0;
    for (size_t i = 0; i < len; i++)
    {
        if (buf[i] == '\n')
            lines++;
    }
    lines++;

    char **arr = malloc(lines * sizeof(char *));
    int actual = 0;
    size_t start = 0;

    for (size_t i = 0; i <= len; i++)
    {
        if (i == len || buf[i] == '\n')
        {
            size_t llen = i - start;
            char *str = malloc(llen + 1);
            memcpy(str, buf + start, llen);
            str[llen] = '\0';
            arr[actual++] = str;
            start = i + 1;
        }
    }

    for (int i = actual - 1; i >= 0; i--)
    {
        if (strlen(arr[i]) > 0)
        {
            if (shownums)
                printf("%d %s\n", (*lcount)++, arr[i]);
            else
                printf("%s\n", arr[i]);
        }
        free(arr[i]);
    }
    free(arr);
}

void peeksing(int fd, int shownums, int rev, int *lcount)
{
    size_t cap = 4096;
    size_t tot = 0;
    char *buf = malloc(cap);

    ssize_t bytes;
    while ((bytes = read(fd, buf + tot, cap - tot - 1)) > 0)
    {
        tot += bytes;
        if (tot >= cap - 1)
        {
            cap *= 2;
            buf = realloc(buf, cap);
        }
    }
    buf[tot] = '\0';

    if (rev)
        peekrev(buf, tot, shownums, lcount);
    else
        peeknorm(buf, tot, shownums, lcount);

    free(buf);
}

void execpeek(token *args)
{
    int shownums = 0;
    int rev = 0;
    int hasfiles = 0;
    char *fnames[128];
    int fcount = 0;

    while (args != NULL && args->type == tokenword)
    {
        if (args->val[0] == '-')
        {
            for (int i = 1; args->val[i] != '\0'; i++)
            {
                if (args->val[i] == 'n')
                    shownums = 1;
                else if (args->val[i] == 'r')
                    rev = 1;
                else
                {
                    if (strcmp(args->val, "-") == 0)
                    {
                        fnames[fcount++] = "-";
                        hasfiles = 1;
                        break;
                    }
                    printf("peek: invalid option -- '%c'\n", args->val[i]);
                    return;
                }
            }
            if (strcmp(args->val, "-") == 0)
            {
                args = args->next;
                continue;
            }
        }
        else
        {
            fnames[fcount++] = args->val;
            hasfiles = 1;
        }
        args = args->next;
    }

    if (!hasfiles)
    {
        int lcount = 1;
        peeksing(STDIN_FILENO, shownums, rev, &lcount);
        return;
    }

    int lcount = 1;
    for (int i = 0; i < fcount; i++)
    {
        if (strcmp(fnames[i], "-") == 0)
        {
            peeksing(STDIN_FILENO, shownums, rev, &lcount);
            continue;
        }

        struct stat st;
        if (stat(fnames[i], &st) != 0)
        {//stat function is a standard system call in c that retrieves metadata about a file. Instead of reading contents of a file stat looks at the file properties 
            printf("peek: no such file or directory\n");
            continue;
        }
        // it is a standard c macro used to check if a specific path points to a directory rather than a regular text or binary fiel 
        if (S_ISDIR(st.st_mode))
        {
            printf("peek: is a directory\n");
            continue;
        }

        int fd = open(fnames[i], O_RDONLY);
        if (fd < 0)
        {
            printf("peek: no such file or directory\n");
            continue;
        }

        peeksing(fd, shownums, rev, &lcount);
        close(fd);
    }
}