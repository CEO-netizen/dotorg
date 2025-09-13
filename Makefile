CC=gcc
CFLAGS=-Wall -Wextra -g `pkg-config --cflags gtk+-3.0`
LDFLAGS=`pkg-config --libs gtk+-3.0`

SRCS=src/main.c src/lexer.c src/parser.c src/interpreter.c
OBJS=src/main.o src/lexer.o src/parser.o src/interpreter.o
TARGET=org

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $(TARGET) $^

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) ../$(TARGET)

.PHONY: all clean
