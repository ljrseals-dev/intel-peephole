// sse41_peephole_verifier.cpp
// Build: g++ -std=c++20 -O2 -Wall -Wextra sse41_peephole_verifier.cpp -o verifier
// Run:   ./verifier

#include <cstdint>
#include <iostream>
#include <iomanip>
#include <array>
#include <vector>
#include <string>
#include <cassert>

// ============================================================================
// 1. SSE4.1 Semantic Primitives
// ============================================================================

// Bit-exact emulation of x86 PAVGB: (a + b + 1) >> 1
static inline uint8_t pavgb_scalar(uint8_t a, uint8_t b) {
    return static_cast<uint8_t>((static_cast<uint16_t>(a) + static_cast<uint16_t>(b) + 1u) >> 1);
}

// Bit-exact emulation of x86 PAVGW
static inline uint16_t pavgw_scalar(uint16_t a, uint16_t b) {
    return static_cast<uint16_t>((static_cast<uint32_t>(a) + static_cast<uint32_t>(b) + 1u) >> 1);
}

// Correct scalar reference: floor((a + b + 1) / 3) with 9-bit intermediate
static inline uint8_t div3_reference(uint8_t a, uint8_t b) {
    uint16_t s = static_cast<uint16_t>(a) + static_cast<uint16_t>(b) + 1u;
    return static_cast<uint8_t>(s / 3u);
}

// Exact magic-number division by 3 for unsigned 16-bit s in [1..511]:
// floor(s / 3) == (s * 0xAAAB) >> 17
static inline uint8_t div3_magic(uint8_t a, uint8_t b) {
    uint16_t s = static_cast<uint16_t>(a) + static_cast<uint16_t>(b) + 1u;
    uint32_t prod = static_cast<uint32_t>(s) * 0xAAABu; // 0xAAAB = ceil(2^17 / 3)
    return static_cast<uint8_t>(prod >> 17);
}

// ============================================================================
// 2. Simulated ISPC Peephole Optimizer
// ============================================================================

enum class OptMode {
    BUGGY_ISPC_1_32_0, // Matches divisor <= 3 to pavgb
    FIXED_PEEPHOLE     // Only divisor == 2 uses pavgb; divisor == 3 uses magic mulhi
};

static inline uint8_t lower_expr(uint8_t a, uint8_t b, uint32_t divisor, OptMode mode) {
    // Pattern: (a + b + 1) / divisor
    if (mode == OptMode::BUGGY_ISPC_1_32_0 && divisor <= 3u) {
        return pavgb_scalar(a, b); // Emits pavgb / pavgw
    }
    if (divisor == 2u) {
        return pavgb_scalar(a, b);
    }
    if (divisor == 3u) {
        return div3_magic(a, b);
    }
    uint16_t s = static_cast<uint16_t>(a) + static_cast<uint16_t>(b) + 1u;
    return static_cast<uint8_t>(s / divisor);
}

// ============================================================================
// 3. Exhaustive 65,536-Pair Verifier
// ============================================================================

struct ExhaustiveReport {
    uint32_t total_pairs = 0;
    uint32_t buggy_vs_ref_wrong = 0;
    uint32_t buggy_vs_ref_match = 0;
    uint32_t buggy_vs_avg2_match = 0;
    uint32_t fixed_vs_ref_wrong = 0;
    uint32_t magic_vs_ref_wrong = 0;
    uint8_t f10_19_buggy = 0;
    uint8_t f10_19_ref = 0;
    uint8_t f10_19_fixed = 0;
};

ExhaustiveReport run_exhaustive_verification() {
    ExhaustiveReport rep;
    rep.f10_19_buggy = lower_expr(10, 19, 3, OptMode::BUGGY_ISPC_1_32_0);
    rep.f10_19_ref   = div3_reference(10, 19);
    rep.f10_19_fixed = lower_expr(10, 19, 3, OptMode::FIXED_PEEPHOLE);

    for (uint32_t a = 0; a < 256; ++a) {
        for (uint32_t b = 0; b < 256; ++b) {
            uint8_t ua = static_cast<uint8_t>(a);
            uint8_t ub = static_cast<uint8_t>(b);
            rep.total_pairs++;

            uint8_t ref   = div3_reference(ua, ub);
            uint8_t buggy = lower_expr(ua, ub, 3, OptMode::BUGGY_ISPC_1_32_0);
            uint8_t fixed = lower_expr(ua, ub, 3, OptMode::FIXED_PEEPHOLE);
            uint8_t avg2  = pavgb_scalar(ua, ub);
            uint8_t magic = div3_magic(ua, ub);

            if (buggy != ref) rep.buggy_vs_ref_wrong++;
            else              rep.buggy_vs_ref_match++;

            if (buggy == avg2) rep.buggy_vs_avg2_match++;
            if (fixed != ref)  rep.fixed_vs_ref_wrong++;
            if (magic != ref)  rep.magic_vs_ref_wrong++;
        }
    }
    return rep;
}

// ============================================================================
// 4. SIMD Vector Lane Test (i8x16)
// ============================================================================

struct Vec16u8 {
    std::array<uint8_t, 16> lanes{};
};

static Vec16u8 eval_vector(const Vec16u8& a, const Vec16u8& b, OptMode mode) {
    Vec16u8 out;
    for (size_t i = 0; i < 16; ++i) {
        out.lanes[i] = lower_expr(a.lanes[i], b.lanes[i], 3, mode);
    }
    return out;
}

// ============================================================================
// 5. Optional Architecture Integration Model (ATG4 GPC + GroovaMusic Patch)
// ============================================================================
// Demonstrates how a miscompiled SIMD shader/transpiler kernel in an ATG4
// FPC/STG pipeline or GroovaMusic 4-patch latent stream would propagate error.

struct ATG4PipelineGuard {
    static bool validate_stg_shader_output(const Vec16u8& input_a,
                                           const Vec16u8& input_b,
                                           const Vec16u8& candidate_out) {
        Vec16u8 golden = eval_vector(input_a, input_b, OptMode::FIXED_PEEPHOLE);
        return golden.lanes == candidate_out.lanes;
    }
};

// ============================================================================
// 6. Main
// ============================================================================

int main() {
    std::cout << "=== ISPC 1.32.0 (LLVM 23.1.2) SSE4.1-i8x16 Peephole Verification ===\n\n";

    ExhaustiveReport rep = run_exhaustive_verification();

    std::cout << "[Scalar Repro Case]\n";
    std::cout << "  f(10, 19) buggy (pavgb) : " << static_cast<int>(rep.f10_19_buggy) << " (expected 10 -> " << static_cast<int>(rep.f10_19_ref) << ")\n";
    std::cout << "  f(10, 19) fixed         : " << static_cast<int>(rep.f10_19_fixed) << "\n\n";

    std::cout << "[Exhaustive 65,536 Byte Pairs]\n";
    std::cout << "  Total pairs             : " << rep.total_pairs << "\n";
    std::cout << "  Buggy wrong pairs       : " << rep.buggy_vs_ref_wrong << " / " << rep.total_pairs << "\n";
    std::cout << "  Buggy matching pairs    : " << rep.buggy_vs_ref_match << " (expected 4: (0,0),(0,2),(1,1),(2,0))\n";
    std::cout << "  Buggy matches (a+b+1)/2 : " << rep.buggy_vs_avg2_match << " / " << rep.total_pairs << "\n";
    std::cout << "  Fixed wrong pairs       : " << rep.fixed_vs_ref_wrong << " / " << rep.total_pairs << "\n";
    std::cout << "  Magic-mul wrong pairs   : " << rep.magic_vs_ref_wrong << " / " << rep.total_pairs << "\n\n";

    // Verify SIMD i8x16 lane execution & ATG4 STG guard
    Vec16u8 va{}, vb{};
    for (uint8_t i = 0; i < 16; ++i) {
        va.lanes[i] = static_cast<uint8_t>(i * 10);
        vb.lanes[i] = static_cast<uint8_t>(19 + i * 3);
    }
    Vec16u8 buggy_vec = eval_vector(va, vb, OptMode::BUGGY_ISPC_1_32_0);
    Vec16u8 fixed_vec = eval_vector(va, vb, OptMode::FIXED_PEEPHOLE);

    bool guard_rejects_buggy = !ATG4PipelineGuard::validate_stg_shader_output(va, vb, buggy_vec);
    bool guard_accepts_fixed =  ATG4PipelineGuard::validate_stg_shader_output(va, vb, fixed_vec);

    std::cout << "[SIMD i8x16 & ATG4 FPC/STG Guard]\n";
    std::cout << "  Guard rejects buggy vec : " << std::boolalpha << guard_rejects_buggy << "\n";
    std::cout << "  Guard accepts fixed vec : " << guard_accepts_fixed << "\n\n";

    assert(rep.total_pairs == 65536);
    assert(rep.buggy_vs_ref_wrong == 65532);
    assert(rep.buggy_vs_ref_match == 4);
    assert(rep.buggy_vs_avg2_match == 65536);
    assert(rep.fixed_vs_ref_wrong == 0);
    assert(rep.magic_vs_ref_wrong == 0);
    assert(rep.f10_19_buggy == 15 && rep.f10_19_ref == 10 && rep.f10_19_fixed == 10);
    assert(guard_rejects_buggy && guard_accepts_fixed);

    std::cout << "ALL ASSERTIONS PASSED.\n";
    return 0;
}
