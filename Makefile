CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11

SRC = src/main.c src/server.c src/conn.c src/net.c
TARGET = redis-clone

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)