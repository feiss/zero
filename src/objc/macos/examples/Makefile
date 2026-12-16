CC=clang
CFLAGS=-O2 -fobjc-arc -framework Cocoa

all: rgb paint

rgb: rgb.m ../zero.m
	$(CC) $(CFLAGS) rgb.m -o rgb

paint: paint.m ../zero.m
	$(CC) $(CFLAGS) paint.m -o paint

clean:
	rm -f rgb paint
