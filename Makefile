CC = gcc
CFLAGS = -Wall -fPIC

LDFLAGS = -L.

build: so_stdio.o
	gcc -shared so_stdio.c -o libso_stdio.so

so_stdio.o: so_stdio.c

.PHONY: clean
clean:
	rm -f *.o libso_stdio.so
