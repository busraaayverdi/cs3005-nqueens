CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion
CORE = src/rng.c src/timer.c src/board.c src/population.c src/config.c \
       src/operators.c src/solver.c src/parse.c src/experiment.c
HEADERS = $(wildcard src/*.h)

all: nqueens

nqueens: $(CORE) src/ui.c src/main.c $(HEADERS)
	$(CC) $(CFLAGS) $(CORE) src/ui.c src/main.c -o $@ -lm

run_tests: $(CORE) tests/tests.c $(HEADERS)
	$(CC) $(CFLAGS) -Isrc $(CORE) tests/tests.c -o $@ -lm

test: run_tests
	./run_tests

experiment: nqueens
	./nqueens batch experiments/main.txt

clean:
	rm -f nqueens run_tests nqueens.exe run_tests.exe

.PHONY: all test experiment clean
