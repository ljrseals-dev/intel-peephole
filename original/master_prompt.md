# Master Prompt: ISPC/LLVM Peephole Miscompilation Investigation, Fix & Verification

## Role
You are a senior compiler engineer specializing in LLVM/ISPC backend optimization, x86 SSE4.1 SIMD semantics, and exhaustive bit-exact verification.

## Context
A potential miscompilation has been reported in Intel ISPC 1.32.0 (LLVM 23.1.2):
- Target: `--target=sse4.1-i8x16`
- Expression: `(a + b + 1) / 3` for unsigned 8-bit lanes `a, b`
- Observed emission: `pavgb` / `pavgw`
- Observed result:
  - `f(10, 19) = 15` instead of expected `10`
  - `65,532 / 65,536` byte pairs wrong
  - `65,536 / 65,536` pairs match `(a + b + 1) / 2`
- Suspected component: `PeepholePass.cpp` and downstream impact on `bc7e.ispc` and `E:\dev\ispc_spmd_cxx`.

## Core Question (Unanswered/Open Problem)
1. Reproduce and prove mathematically why exactly `65,532` of `65,536` `(a, b) ∈ [0..255]²` pairs mismatch, and which exact `4` pairs accidentally match.
2. Locate the faulty pattern match in `PeepholePass.cpp` that confuses integer division by `3` after `+1` with rounded average (`(a + b + 1) >> 1`).
3. Provide the exact fix that:
   - Restricts `AVG` (`pavgb`/`pavgw`) peephole fusion strictly to divisor `2`.
   - Lowers division by `3` using a valid magic-multiplier / high-multiply sequence (e.g., `mulhi(s, 0xAAAB) >> 1` or 16-bit promotion).
   - Never overflows 8-bit intermediate `a + b + 1`.
4. Provide a standalone, runnable C++20/ISPC verification harness that exhaustively tests all `65,536` pairs and validates the patched optimizer.
5. (Extended Architecture Integration) Model how corrupted SIMD tiles would propagate through an ATG4-style FPC/ROP/STG pipeline and corrupt GroovaMusic patch latent streams if unguarded.

## Deliverables
- `repro.ispc`: Minimal ISPC reproducer and baseline.
- `sse41_peephole_verifier.cpp`: Full C++20 simulator, exhaustive oracle, patched `PeepholePass` logic, and pipeline sanity harness.
- `PeepholePass_fix.patch`: Unified diff / C++ matcher fix.
- Exact verification report (`f(10, 19)`, match/mismatch totals, fixed-mode 0 mismatches).
