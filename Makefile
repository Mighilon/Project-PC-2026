CC      = gcc
RAYLIB  = raylib
CFLAGS  = -Wall -Wextra -I$(RAYLIB)/include
LDFLAGS = -L$(RAYLIB)/lib -l:libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11

SRC = $(wildcard src/*.c)
OUT = build/game

build: $(SRC)
	$(CC) $(SRC) -o $(OUT) $(CFLAGS) $(LDFLAGS)

run: $(OUT)
	./$(OUT)

