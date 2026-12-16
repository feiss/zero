CC=gcc
CFLAGS=-O2 -Wall
LIBS=-lopengl32 -lgdi32 -luser32

all: rgb.exe indexed.exe noise.exe

%.exe: %.c ../zero.h
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

clean:
	rm -f *.exe
