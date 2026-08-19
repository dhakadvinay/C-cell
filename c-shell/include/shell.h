#ifndef SHELL_H
#define SHELL_H

// Common includes that almost every file will need
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// 'extern' tells the compiler: "This variable exists, but it's defined in main.c"
// This allows any file that includes shell.h to read the home directory path!
extern char shell_home[1024];

#endif