// repro.ispc — Minimal ISPC reproducer for ISPC 1.32.0 (LLVM 23.1.2)
// Compile: ispc repro.ispc --target=sse4.1-i8x16 -O2 -o repro.o -h repro.h

export void compute_div3_buggy(uniform uint8 a[], uniform uint8 b[], uniform uint8 out[], uniform int n) {
    foreach (i = 0 ... n) {
        // Buggy target lowers (a + b + 1) / 3 to pavgb
        out[i] = (uint8)((a[i] + b[i] + 1) / 3);
    }
}

export void compute_div3_reference(uniform uint8 a[], uniform uint8 b[], uniform uint8 out[], uniform int n) {
    foreach (i = 0 ... n) {
        // Explicit 16-bit widening prevents u8 overflow and forces exact division
        int s = (int)a[i] + (int)b[i] + 1;
        out[i] = (uint8)(s / 3);
    }
}
