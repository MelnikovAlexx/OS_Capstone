CC = gcc
CFLAGS = -Wall -Wextra -std=c11

SERVER_SOURCES = server.c protocol.c users.c history.c io.c
CLIENT_SOURCES = client.c io.c

SERVER_OBJECTS = $(SERVER_SOURCES:.c=.o)
CLIENT_OBJECTS = $(CLIENT_SOURCES:.c=.o)

.PHONY: all clean

all: server client

server: $(SERVER_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

client: $(CLIENT_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $&lt; -o $@

clean:
	rm -f *.o server client

