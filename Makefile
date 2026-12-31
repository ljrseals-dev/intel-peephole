.PHONY: test ispc-test

test:
	g++ -std=c++20 -O2 -Wall -Wextra src/sse41_peephole_verifier.cpp -o verifier
	./verifier

ISPC ?= ispc
OPT ?= -O2

ispc-test:
	mkdir -p build
	$(ISPC) src/repro.ispc --target=sse4.1-i8x16 $(OPT) -o build/repro.o -h build/repro.h
	$(ISPC) src/repro.ispc --target=sse4.1-i8x16 $(OPT) --emit-asm -o build/repro.s
	g++ -std=c++20 -O2 -Ibuild test/ispc_caller.cpp build/repro.o -o build/ispc_test
	-grep -nE 'pavg[bw]' build/repro.s
	./build/ispc_test
