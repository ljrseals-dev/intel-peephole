# ISPC pavgb divide-by-3 investigation

Reported: on ISPC 1.32.0, `--target=sse4.1-i8x16`, `(a + b + 1) / 3` computes `(a + b + 1) / 2`.

**Status: unconfirmed.** The C++ program only models the reported behavior.

- `src/repro.ispc`: ISPC reproducer
- `src/sse41_peephole_verifier.cpp`: exhaustive model (`make test`)
- `patch/isRoundedAvg.cpp`: proposed matcher, untested
- `docs/NOTES.md`: patch notes
- `original/`: the supplied prompt, proof, code, diff and expected output (the diff is illustrative and unverified)
- `test/ispc_caller.cpp`: runs the real ISPC kernels on all pairs (`make ispc-test`, or `make ispc-test OPT=-O0`)
