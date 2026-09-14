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

    int non_empty = 0;
    for (int i = 0; i < actual; i++)
    {
        if (strlen(arr[i]) > 0)
            non_empty++;
    }

    int current_num = (*lcount) + non_empty - 1;

    for (int i = actual - 1; i >= 0; i--)
    {
        if (i == actual - 1 && strlen(arr[i]) == 0)
        {
            free(arr[i]);
            continue;
        }

        if (strlen(arr[i]) > 0)
        {
            if (shownums)
                printf("%d %s\n", current_num--, arr[i]);
            else
                printf("%s\n", arr[i]);
        }
        else
        {
            printf("\n");
        }
        free(arr[i]);
    }
    free(arr);

    *lcount += non_empty;
}

void peek_chunked_norm(int fd, int shownums, int *lcount) 
{
    char buf[4096];
    ssize_t bytes;
    int start_of_line = 1;
    int line_has_text = 0;

    while ((bytes = read(fd, buf, sizeof(buf))) > 0) 
    {
        for (int i = 0; i < bytes; i++) 
        {
            if (buf[i] == '\n') 
            {
                printf("\n");
                start_of_line = 1;
                line_has_text = 0;
            } 
            else 
            {
                if (start_of_line) 
                {
                    if (shownums) printf("%d ", (*lcount)++);
                    start_of_line = 0;
                }
                line_has_text = 1;
                putchar(buf[i]);
            }
        }
    }
    if (line_has_text) printf("\n");
}

void peek_chunked_rev(int fd, int shownums, int *lcount) 
{
    off_t filesize = lseek(fd, 0, SEEK_END);
    if (filesize <= 0) return;

    int non_empty = 0;
    if (shownums) 
    {
        lseek(fd, 0, SEEK_SET);
        char buf[4096];
        ssize_t b;
        int len = 0;
        while ((b = read(fd, buf, sizeof(buf))) > 0) 
        {
            for (int i = 0; i < b; i++) 
            {
                if (buf[i] == '\n') 
                {
                    if (len > 0) non_empty++;
                    len = 0;
                } 
                else len++;
            }
        }
        if (len > 0) non_empty++;
    }

    int current_num = (*lcount) + non_empty - 1;

    off_t pos = filesize;
    size_t chunk_size = 4096;
    char *buf = malloc(chunk_size + 1);
    
    char *spill = malloc(1);
    spill[0] = '\0';
    int spill_len = 0;
    int is_eof = 1;

    while (pos > 0) 
    {
        size_t to_read = (pos > (off_t)chunk_size) ? chunk_size : (size_t)pos;
        pos -= to_read;
        
        lseek(fd, pos, SEEK_SET);
        read(fd, buf, to_read);

        int right = to_read;
        for (int i = to_read - 1; i >= 0; i--) 
        {
            if (buf[i] == '\n') 
            {
                int seg_len = right - (i + 1);
                
                if (is_eof && seg_len == 0 && spill_len == 0) 
                {
                    is_eof = 0;
                    right = i;
                    continue;
                }
                is_eof = 0;

                int total_len = seg_len + spill_len;
                if (total_len > 0) 
                {
                    if (shownums) printf("%d ", current_num--);
                    fwrite(buf + i + 1, 1, seg_len, stdout);
                    if (spill_len > 0) fwrite(spill, 1, spill_len, stdout);
                    printf("\n");
                } 
                else 
                {
                    printf("\n"); 
                }

                spill_len = 0;
                spill = realloc(spill, 1);
                spill[0] = '\0';
                right = i;
            }
        }
        
        if (right > 0) 
        {
            char *new_spill = malloc(right + spill_len + 1);
            memcpy(new_spill, buf, right);
            memcpy(new_spill + right, spill, spill_len);
            new_spill[right + spill_len] = '\0';
            free(spill);
            spill = new_spill;
            spill_len += right;
        }
    }

    if (spill_len > 0) 
    {
        if (shownums) printf("%d ", current_num--);
        fwrite(spill, 1, spill_len, stdout);
        printf("\n");
    }

    free(spill);
    free(buf);
    *lcount += non_empty;
}

void peeksing(int fd, int shownums, int rev, int *lcount)
{
    off_t current_pos = lseek(fd, 0, SEEK_CUR);
    int is_seekable = (current_pos != (off_t)-1);

    if (is_seekable) 
    {
        if (rev) peek_chunked_rev(fd, shownums, lcount);
        else peek_chunked_norm(fd, shownums, lcount);
    } 
    else 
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

        if (rev) peekrev(buf, tot, shownums, lcount);
        else peeknorm(buf, tot, shownums, lcount);

        free(buf);
    }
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
        {
            printf("peek: no such file or directory\n");
            continue;
        }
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