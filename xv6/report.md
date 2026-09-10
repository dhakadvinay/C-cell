eek (-(n|r)*)* filename*

Purpose: The peek command concatenates the contents of one or more given files (or standard input) and then prints it to the standard output.

Requirements:

“n”: counts the number of non-empty lines in the input. The line number must be printed before the corresponding line.
“r”: print the contents of the input in reverse line order. For seekable input (regular files), use lseek to read the file backwards in fixed-size chunks rather than loading it all into memory at once. For non-seekable input (pipes, standard input), buffering the full input before reversing is allowed.
When both flags are set, print the contents of the file in reverse order, with its corresponding line number.
When no flag is set, print the contents of the file as is.
If more than one file is provided, concatenate their contents in the given order.
When -r is combined with multiple files, each file’s lines are reversed independently before concatenation; the overall file order given on the command line is preserved.
If no filename is provided, or when filename is -, read from standard input.
If filename does not exist, print peek: no such file or directory
If filename is a directory, print peek: is a directory