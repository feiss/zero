SWIFT=swiftc
SWIFTFLAGS=-O

all: paint

paint: paint.swift ../../zero.swift
	$(SWIFT) $(SWIFTFLAGS) ../../zero.swift paint.swift -o paint

clean:
	rm -f paint
