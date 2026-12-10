CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude

TARGET = build/hw6
SRCS = src/main.c src/proc_sum.c src/proc_count.c src/proc_min.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all run clean