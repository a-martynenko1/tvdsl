CC = gcc
CFLAGS = -Wall -Wextra -O2

all: build/channel

build/channel: model/channel.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $<

run-c: build/channel
	./build/channel

run-spin:
	bash scripts/run_spin.sh

run-nusmv:
	bash scripts/run_nusmv.sh

clean:
	rm -rf build pan pan.* results/*.txt results/*.out

.PHONY: all run-c run-spin run-nusmv clean