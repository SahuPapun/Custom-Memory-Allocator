CC = gcc
CFLAGS = -Wall -Wextra -std=c11

all: test_allocator

test_allocator: allocator.c test_allocator.c allocator.h
	$(CC) $(CFLAGS) -o test_allocator allocator.c test_allocator.c

run: test_allocator
	./test_allocator

clean:
	rm -f test_allocator
