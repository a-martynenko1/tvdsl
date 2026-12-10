CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -Iinclude
SRC = src/main.c src/ast.c src/ir.c src/cfg.c src/opt.c src/liveness.c src/color.c
OBJ = $(SRC:.c=.o)
TARGET = hw4

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean