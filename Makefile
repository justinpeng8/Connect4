PORT ?= 32239

CC = gcc
CFLAGS = -Wall -Wextra -DPORT=$(PORT)

all: server client

server: server.o game_logic/game.o
	$(CC) $(CFLAGS) -o server server.o game_logic/game.o

client: client.o game_logic/game.o
	$(CC) $(CFLAGS) -o client client.o game_logic/game.o

server.o: server.c server.h game_logic/game.h
	$(CC) $(CFLAGS) -c server.c -o server.o

client.o: client.c server.h game_logic/game.h
	$(CC) $(CFLAGS) -c client.c -o client.o

game_logic/game.o: game_logic/game.c game_logic/game.h
	$(CC) $(CFLAGS) -c game_logic/game.c -o game_logic/game.o

clean:
	rm -f server client server.o client.o game_logic/game.o

.PHONY: all clean
