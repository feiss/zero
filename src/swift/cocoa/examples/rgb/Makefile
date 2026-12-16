SWIFT=swiftc
SWIFTFLAGS=-O

all: rgb

rgb: rgb.swift ../../zero.swift
	$(SWIFT) $(SWIFTFLAGS) ../../zero.swift rgb.swift -o rgb

clean:
	rm -f rgb
