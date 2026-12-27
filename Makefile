
# C Quest - Raylib Build

SRC := $(wildcard src/*.c)

CFLAGS := -O2 -Wall -Wno-missing-field-initializers -Wno-unused-parameter

ifeq ($(OS),Windows_NT)

    RAYLIB_INCLUDE := C:/raylib/w64devkit/include
    RAYLIB_LIB := C:/raylib/w64devkit/lib

    OUT := cquest.exe

    CFLAGS += -I$(RAYLIB_INCLUDE) -IC:/raylib/raylib/src
    LIBS := -L$(RAYLIB_LIB) -lraylib -lopengl32 -lgdi32 -lwinmm

else ifeq ($(shell uname -s),Darwin)

    OUT := cquest
    LIBS := -lraylib -framework IOKit -framework Cocoa -framework OpenGL

else

    OUT := cquest
    LIBS := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

endif

$(OUT): $(SRC) src/game.h
	$(CC) $(CFLAGS) $(SRC) $(LIBS) -o $(OUT)

run: $(OUT)
	./$(OUT)

clean:
	rm -f cquest cquest.exe

.PHONY: run clean
