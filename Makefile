# Name: Matthew Mohamed
# Plegde: I pledge my honor that I have abided by the Stevens Honor System

CC = gcc
CFLAGS = -Wall

all: server client
	@echo "* Building server and client..."
	$(CC) $(CFLAGS) server.c -o server
	$(CC) $(CFLAGS) client.c -o client

server:
	@echo "* Compiling server..."
	$(CC) $(CFLAGS) server.c -o server

client:
	@echo "* Compiling client..."
	$(CC) $(CFLAGS) client.c -o client

clean:
	@echo "Cleaning up..."
	rm -f server client