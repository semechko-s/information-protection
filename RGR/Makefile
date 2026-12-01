CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
LDLIBS = -lcrypto

.PHONY: all clean

all: zk_color generator

zk_color: main.c gui.c proof.h common.h
	$(CC) $(CFLAGS) $(LDFLAGS) main.c gui.c -o $@ $(LDLIBS) -lX11 -lm

generator: generator.c common.h
	$(CC) $(CFLAGS) $(LDFLAGS) generator.c -o $@ $(LDLIBS)

clean:
	rm -f zk_color generator
