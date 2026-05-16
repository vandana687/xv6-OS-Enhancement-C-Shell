CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
LIBS = -lcrypto


UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
   
    CFLAGS += -I$(shell brew --prefix openssl)/include
    LDFLAGS += -L$(shell brew --prefix openssl)/lib
endif


CLIENT_SOURCES = client.c
SERVER_SOURCES = server.c
HEADERS = sham.h


TARGETS = client server

.PHONY: all clean

all: $(TARGETS)

client: $(CLIENT_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(CLIENT_SOURCES) $(LIBS)

server: $(SERVER_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SERVER_SOURCES) $(LIBS)

clean:
	rm -f $(TARGETS) *.o client_log.txt server_log.txt


test-file: client server
	@echo "Testing file transfer mode..."
	@echo "Start server with: ./server 8080"
	@echo "Then run client with: ./client localhost 8080 input.txt output.txt"

test-chat: client server
	@echo "Testing chat mode..."
	@echo "Start server with: ./server 8080 --chat"
	@echo "Then run client with: ./client localhost 8080 --chat"

test-loss: client server
	@echo "Testing with packet loss..."
	@echo "Start server with: ./server 8080 0.1"
	@echo "Then run client with: ./client localhost 8080 input.txt output.txt 0.1"


debug-client: $(CLIENT_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -DDEBUG -g -O0 $(LDFLAGS) -o client $(CLIENT_SOURCES) $(LIBS)

debug-server: $(SERVER_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -DDEBUG -g -O0 $(LDFLAGS) -o server $(SERVER_SOURCES) $(LIBS)


help:
	@echo "Available targets:"
	@echo "  all         - Build both client and server"
	@echo "  client      - Build client only"
	@echo "  server      - Build server only"
	@echo "  clean       - Remove built files and logs"
	@echo "  test-file   - Instructions for testing file transfer"
	@echo "  test-chat   - Instructions for testing chat mode"
	@echo "  test-loss   - Instructions for testing packet loss"
	@echo "  debug-*     - Build with debug symbols"
	@echo "  help        - Show this help message"
	@echo ""
	@echo "Usage examples:"
	@echo "  File transfer: ./client <ip> <port> <input_file> <output_file> [loss_rate]"
	@echo "  Chat mode:     ./client <ip> <port> --chat [loss_rate]"
	@echo "  Server:        ./server <port> [--chat] [loss_rate]"
	@echo ""
	@echo "Environment variables:"
	@echo "  RUDP_LOG=1  - Enable verbose logging to *_log.txt files"