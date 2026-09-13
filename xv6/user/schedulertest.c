// #include "kernel/types.h"
// #include "kernel/stat.h"
// #include "user/user.h"

// void doio(void) {
//     for (int i = 0; i < 10; i++) {
//         sleep(1); 
//     }
//     exit(0);
// }

// void docpu(void) {
//     for (long i = 0; i < 100000000; i++) {
//         asm volatile("nop"); 
//     }
//     exit(0);
// }

// int main(int argc, char *argv[]) {
//     int pids[5];
//     printf("starting schedulertest...\n");

//     for (int i = 0; i < 5; i++) {
//         pids[i] = fork();
//         if (pids[i] == 0) {
//             if (i % 2 == 0) {
//                 docpu(); // CPU bound
//             } else {
//                 doio();  // I/O bound
//             }
//         }
//     }

//     for (int i = 0; i < 5; i++) {
//         wait(0);
//     }

//     printf("schedulertest complete\n");
//     exit(0);
// }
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
    // Reduced from 100,000,000 to 1,000,000
    for (long i = 0; i < 1000000; i++) {
        asm volatile("nop"); 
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
            if (i % 2 == 0) {
                docpu(i); // CPU bound
            } else {
                doio(i);  // I/O bound
            }
        }
    }

    for (int i = 0; i < 5; i++) {
        wait(0);
    }

    printf("schedulertest complete\n");
    exit(0);
}