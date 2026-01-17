# Compilador e flags
CC      := gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra -Wshadow -Wpointer-arith -Wcast-qual
LDFLAGS := 
TARGET  := sorting

SRC := main.c utils.c bubble.c shell.c quick.c insertion.c selection.c
OBJ := $(SRC:.c=.o)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

%.o: %.c sort.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET)
