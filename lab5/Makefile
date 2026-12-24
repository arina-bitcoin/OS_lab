CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -O2
PIC     = -fPIC

all: libimpl1.so libimpl2.so program1 program2

libimpl1.so: implementation1.c functions.h
	$(CC) $(CFLAGS) $(PIC) -shared -o $@ implementation1.c -lm

libimpl2.so: implementation2.c functions.h
	$(CC) $(CFLAGS) $(PIC) -shared -o $@ implementation2.c -lm


program1: program1.c functions.h libimpl1.so
	$(CC) $(CFLAGS) -o $@ program1.c -L. -limpl1 -Wl,-rpath,.

program2: program2.c functions.h
	$(CC) $(CFLAGS) -o $@ program2.c -ldl

clean:
	rm -f libimpl1.so libimpl2.so program1 program2

.PHONY: all clean
