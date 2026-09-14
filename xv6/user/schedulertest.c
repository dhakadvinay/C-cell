#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void doio(int id) {
    for (int i = 0; i < 3; i++) {
        sleep(1); 
        printf("IO process %d tick %d\n", id, i);
    }
    exit(0);
}

void docpu(int id) {
    volatile long dummy = 0;
    // 500 million un-optimizable iterations
    for (long i = 0; i < 1000000000; i++) {
        dummy += i;
    }
    printf("CPU process %d done\n", id);
    exit(0);
}

int main(int argc, char *argv[]) {
    int pids[5];
    printf("starting schedulertest...\n");

    for (int i = 0; i < 5; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            if (i % 2 == 0) docpu(i);
            else doio(i);
        }
    }

    for (int i = 0; i < 5; i++) wait(0);
    printf("schedulertest complete\n");
    exit(0);
}
