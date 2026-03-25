CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99 $(shell sdl2-config --cflags)
LDFLAGS = $(shell sdl2-config --libs) -lm
SRC     = src/main.c src/maze.c src/pacman.c src/ghost.c src/game.c src/sprites.c
OBJ     = $(SRC:.c=.o)
TARGET  = pacman

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c src/main.h
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET)
