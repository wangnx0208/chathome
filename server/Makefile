CC = gcc
CFLAGS = -Wall -g -Iinclude
LIBS = -lmysqlclient -lpthread -lcrypto -lssl -ljson-c

SRC = src/main.c src/db.c src/user.c src/socket.c src/chat.c
TARGET = chatserver

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
