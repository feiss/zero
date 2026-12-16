CC=gcc
CFLAGS=-O2 -Wall $(shell sdl2-config --cflags)
LIBS=$(shell sdl2-config --libs)

all: rgb paint

rgb: rgb.c ../zero.h
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

paint: paint.c ../zero.h
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

clean:
	rm -f rgb paint
