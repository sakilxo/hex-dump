CC = clang
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -O2 -Iinclude

TARGET = hex-dump
SRC = src/main.c src/hexdump.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)