test:
	g++ -std=c++20 -O2 -Wall -Wextra src/sse41_peephole_verifier.cpp -o verifier
	./verifier
