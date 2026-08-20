cc = gcc
cflags = -std=c23 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm
srcdir = src
incdir = include
src = $(wildcard $(srcdir)/*.c)
obj = $(src:.c=.o)
target = shell.out

all: $(target)

$(target): $(obj)
	$(cc) $(cflags) -o $@ $^

$(srcdir)/%.o: $(srcdir)/%.c
	$(cc) $(cflags) -I$(incdir) -c $< -o $@

clean:
	rm -f $(srcdir)/*.o $(target)

.PHONY: all clean