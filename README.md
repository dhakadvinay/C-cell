# C-Shell (OSN Mini-Project 1)

A custom UNIX command-line shell built entirely in C from scratch. No `system()` or `popen()` shortcuts—just raw POSIX system calls and manual memory management.

## What's Inside

### Part A: The Engine
* Hand-rolled REPL, lexer, and parser. 
* Safely tokenizes raw input, handles escaped spaces/quotes, and enforces strict right-linear grammar rules before attempting to execute anything.

### Part B: Custom Built-ins
These commands manipulate the file system directly without calling standard Linux binaries:
* `hop`: Like `cd`, but with a custom Frecency algorithm (backed by a Max-Heap priority queue) to jump to your most-used folders.
* `reveal`: A lightweight `ls` that uses a Min-Heap for perfect ASCII sorting and a recursive DFS for tree views (`-t`).
* `peek`: Combines `cat` and `tac`. Uses `lseek()` to read massive files backwards in chunks so it doesn't blow up RAM.
* `locate`: Manually traverses the system `$PATH` to resolve executables.

### Part C: Pipes & Redirection
The heavy lifting. Manually wires `fork()`, `pipe()`, and `dup2()` to handle complex execution chains:
* Handles indefinite pipelines (`cmd1 | cmd2 | cmd3`).
* Groups multiple input files (`< f1 < f2`) into a single continuous stream via hidden temp files.
* Broadcasts output to multiple files simultaneously (`> f1 > f2`) using a hidden grandchild "tee" process.

## How to Run

```bash
make all
./shell.out