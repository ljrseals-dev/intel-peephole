# Peephole notes

Fuse to `pavgb`/`pavgw` only for a true rounded average. `patch/isRoundedAvg.cpp` is **untested**: the real `PeepholePass.cpp` was not retrieved. Replace the existing average match with a call to it and keep the code that emits the average. Divide-by-3 then falls through to LLVM's normal lowering.

It skips orderings such as `(a + 1) + b`. That can cost an optimization but won't change results.

This is ISPC's CPU SIMD path, not a GPU pixel shader. After rebuilding, run all 65,536 pairs for `/2` and `/3`: both should have zero mismatches, and only `/2` should show `pavgb`.
