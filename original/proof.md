# Mathematical Proof of the 65,532 / 65,536 Counts

For a, b ∈ {0, ..., 255}, let s = a + b + 1 ∈ [1, 511].

· Expected: E(a, b) = ⌊s / 3⌋
· Buggy pavgb: B(a, b) = ⌊s / 2⌋

They are equal only when ⌊s / 3⌋ == ⌊s / 2⌋:

· s = 1 (a + b = 0): 1/3 = 0, 1/2 = 0 → match. Pair: (0, 0) (1 pair)
· s = 2 (a + b = 1): 2/3 = 0, 2/2 = 1 → mismatch.
· s = 3 (a + b = 2): 3/3 = 1, 3/2 = 1 → match. Pairs: (0, 2), (1, 1), (2, 0) (3 pairs)
· For s ≥ 4: ⌊s / 3⌋ < ⌊s / 2⌋ strictly.

Total matching pairs: 1 + 3 = 4.
Total wrong pairs: 65,536 - 4 = 65,532.
For (10, 19): s = 30, E = 10, B = 15.
