#include <time.h>
#include <sys/stat.h>
#include "shell.h"
#include "builtin.h"

#define frecency ".hop_frecency"
#define maxlimit 1000

typedef struct {
    char path[1024];
    int freq;
    long lastacc;
} dbentry;

typedef struct {
    char path[1024];
    double score;
} matchnode;

typedef struct {
    matchnode data[maxlimit];
    int size;
} matchpq;

void swap(matchnode *a, matchnode *b) {
    matchnode temp = *a; 
    *a = *b; 
    *b = temp;
}

void push(matchpq *pq, const char *path, double score) {
    if (pq->size >= maxlimit) return;
    int i = pq->size++;
    strcpy(pq->data[i].path, path);
    pq->data[i].score = score;

    while (i != 0 && pq->data[(i - 1) / 2].score < pq->data[i].score) {
        swap(&pq->data[i], &pq->data[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
}

matchnode pop(matchpq *pq) {
    matchnode root = pq->data[0];
    pq->data[0] = pq->data[--pq->size];
    int i = 0;
    while (2 * i + 1 < pq->size) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int largest = left;
        if (right < pq->size && pq->data[right].score > pq->data[left].score) largest = right;
        if (pq->data[i].score >= pq->data[largest].score) break;
        swap(&pq->data[i], &pq->data[largest]);
        i = largest;
    }
    return root;
}

void getfrecency(char *path) {
    snprintf(path, 2048, "%s/%s", shellhome, frecency);
}

void update(const char *dirpath) {
    char path[2048];
    getfrecency(path);

    dbentry entries[maxlimit];
    int count = 0;
    int found = 0;

    FILE *f = fopen(path, "r");
    if (f) {
        while (count < maxlimit && fscanf(f, "%1023[^,],%d,%ld\n", entries[count].path, &entries[count].freq, &entries[count].lastacc) == 3) {
            if (strcmp(entries[count].path, dirpath) == 0) {
                entries[count].freq++;
                entries[count].lastacc = (long)time(NULL);
                found = 1;
            }
            count++;
        }
        fclose(f);
    }

    if (!found && count < maxlimit) {
        strcpy(entries[count].path, dirpath);
        entries[count].freq = 1;
        entries[count].lastacc = (long)time(NULL);
        count++;
    }

    f = fopen(path, "w");
    if (f) {
        for (int i = 0; i < count; i++) {
            fprintf(f, "%s,%d,%ld\n", entries[i].path, entries[i].freq, entries[i].lastacc);
        }
        fclose(f);
    }
}

int findbest(const char *name, char *best) {
    char path[2048];
    getfrecency(path);

    FILE *f = fopen(path, "r");
    if (!f) return 0; 

    matchpq pq = { .size = 0 };
    char dirpath[1024];
    int freq;
    long lastacc;
    long now = (long)time(NULL);

// Read the directory string into dirpath, not path
    while (fscanf(f, "%1023[^,],%d,%ld\n", dirpath, &freq, &lastacc) == 3) {
        // Now strstr is checking the actual directory name
        if (strstr(dirpath, name) != NULL) {
            struct stat st;
            // stat must also check dirpath to ensure the folder still exists
            if (stat(dirpath, &st) == 0 && S_ISDIR(st.st_mode)) {
                long diff = now - lastacc;
                if (diff < 0) diff = 0;
                double score = (double)freq * 10000.0 / (double)(diff + 1);
                push(&pq, dirpath, score);
            }
        }
    }
    fclose(f);

    if (pq.size > 0) {
        matchnode top = pop(&pq);
        strcpy(best, top.path);
        return 1;
    }
    return 0;
}

void exechop(const char *arg) {
    char cwd[1024];
    if (!getcwd(cwd, sizeof(cwd))){
        perror("hop: getcwd failed");
        return;
    }

    char tdir[1024] = {0};

    if (arg == NULL || strcmp(arg, "~") == 0) strcpy(tdir, shellhome);
    else if (strcmp(arg, "-") == 0) {
        if (strlen(prevdir) == 0) return; 
        strcpy(tdir, prevdir);
    } 
    else if (strcmp(arg, ".") == 0) {
        update(cwd); 
        return; 
    }
    else strcpy(tdir, arg);
    
    int ok = 0;

    if (chdir(tdir) == 0) ok = 1;
    else {
        char best[1024] = {0};
        if (findbest(arg, best) && chdir(best) == 0) ok = 1;
        else printf("hop: no such directory\n");
    }

    if (ok) {
        strcpy(prevdir, cwd);
        char ncwd[1024];
        if (getcwd(ncwd, sizeof(ncwd))) update(ncwd);
    }
}