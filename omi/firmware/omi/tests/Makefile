# Host unit tests (no Zephyr / NCS toolchain required).
CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Werror -I../src

.PHONY: test clean

test: test_live_voice
	./test_live_voice

test_live_voice: test_live_voice.c ../src/live_voice.c ../src/lib/core/live_voice.h
	$(CC) $(CFLAGS) -o $@ test_live_voice.c ../src/live_voice.c -lm

clean:
	rm -f test_live_voice
