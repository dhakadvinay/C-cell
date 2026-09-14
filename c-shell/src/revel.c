#include <dirent.h>
#include <sys/stat.h>
#include "shell.h"
#include "builtin.h"

typedef struct
{
    char name[256];
    char path[1024];
    int isdir;
} filenode;

typedef struct
{
    filenode data[1024];
    int size;
} filepq;

void swapnodes(filenode *a, filenode *b)
{
    filenode temp = *a;
    *a = *b;
    *b = temp;
}

void pqpush(filepq *pq, const char *name, const char *path, int isdir)
{
    if (pq->size >= 1024)
        return;
    int i = pq->size++;
    strcpy(pq->data[i].name, name);
    strcpy(pq->data[i].path, path);
    pq->data[i].isdir = isdir;

    while (i != 0 && strcmp(pq->data[(i - 1) / 2].name, pq->data[i].name) > 0)
    {
        swapnodes(&pq->data[i], &pq->data[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
}

filenode pqpop(filepq *pq)
{
    filenode root = pq->data[0];
    pq->data[0] = pq->data[--pq->size];
    int i = 0;

    while (2 * i + 1 < pq->size)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int small = left;
        if (right < pq->size && strcmp(pq->data[right].name, pq->data[left].name) < 0)
        {
            small = right;
        }
        if (strcmp(pq->data[i].name, pq->data[small].name) <= 0)
            break;
        swapnodes(&pq->data[i], &pq->data[small]);
        i = small;
    }
    return root;
}

void doreveal(const char *bpath, const char *prefix, int showhid, int istree)
{
    DIR *dir = opendir(bpath);
    if (!dir)
    {
        printf("reveal: no such directory\n");
        return;
    }

    filepq pq = {.size = 0};
    struct dirent *ent;
    struct stat st;

    while ((ent = readdir(dir)) != NULL)
    {
        if (!showhid && ent->d_name[0] == '.')
            continue;
        if (istree && (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0))
            continue;

        char fpath[1024];
        snprintf(fpath, sizeof(fpath), "%s/%s", bpath, ent->d_name);
        stat(fpath, &st);

        pqpush(&pq, ent->d_name, fpath, S_ISDIR(st.st_mode));
    }
    closedir(dir);

    while (pq.size > 0)
    {
        filenode node = pqpop(&pq);
        
        // Append slash only if it is a directory AND the -t flag is active
        const char *slash = (istree && node.isdir) ? "/" : "";

        if (prefix[0] == '\0')
        {
            printf("%s%s\n", node.name, slash);
        }
        else
        {
            printf("%s/%s%s\n", prefix, node.name, slash);
        }

        if (istree && node.isdir)
        {
            char newpre[1024];
            if (prefix[0] == '\0')
                snprintf(newpre, sizeof(newpre), "%s", node.name);
            else
                snprintf(newpre, sizeof(newpre), "%s/%s", prefix, node.name);

            doreveal(node.path, newpre, showhid, istree);
        }
    }
}

void execreveal(token *args)
{
    int showhid = 0;
    int istree = 0;
    char tdir[1024] = ".";
    int dir_set = 0;

    while (args != NULL && args->type == tokenword)
    {
        if (args->val[0] == '-' && args->val[1] != '\0')
        {
            for (int i = 1; args->val[i] != '\0'; i++)
            {
                if (args->val[i] == 'a')
                    showhid = 1;
                else if (args->val[i] == 't')
                    istree = 1;
                else
                {
                    printf("reveal: invalid syntax\n");
                    return;
                }
            }
        }
        else
        {
            if (dir_set)
            {
                printf("reveal: invalid syntax\n");
                return;
            }
            dir_set = 1;

            if (strcmp(args->val, "~") == 0)
            {
                strcpy(tdir, shellhome);
            }
            else if (strcmp(args->val, "-") == 0)
            {
                // Handle the previous directory fallback
                if (strlen(prevdir) == 0)
                {
                    printf("reveal: no such directory\n");
                    return;
                }
                strcpy(tdir, prevdir);
            }
            else
            {
                strcpy(tdir, args->val);
            }
        }
        args = args->next;
    }

    doreveal(tdir, "", showhid, istree);
}