CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c11
TARGET  = funny_lexer

SRCS = lexer.c dfa.c tests.c main.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) dfa.json

run: $(TARGET)
	./$(TARGET) --out dfa.json --tests

.PHONY: all clean run