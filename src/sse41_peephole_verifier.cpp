// Model of the reported bug. It does NOT run ISPC output.
// Build: g++ -std=c++20 -O2 -Wall -Wextra sse41_peephole_verifier.cpp -o verifier
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

static inline uint8_t pavgb_scalar(uint8_t a, uint8_t b) {
    return static_cast<uint8_t>((a + b + 1) >> 1);
}
static inline uint8_t div3_reference(uint8_t a, uint8_t b) {
    return static_cast<uint8_t>((a + b + 1) / 3);
}
static inline uint8_t div3_magic(uint8_t a, uint8_t b) {
    uint32_t s = static_cast<uint32_t>(a) + b + 1u;
    return static_cast<uint8_t>((s * 0xAAABu) >> 17);
}

enum class OptMode { BUGGY_MODEL, FIXED_PEEPHOLE };

static inline uint8_t lower_expr(uint8_t a, uint8_t b, uint32_t divisor, OptMode mode) {
    if (mode == OptMode::BUGGY_MODEL && divisor <= 3u) return pavgb_scalar(a, b);
    if (divisor == 2u) return pavgb_scalar(a, b);
    if (divisor == 3u) return div3_magic(a, b);
    return static_cast<uint8_t>((a + b + 1u) / divisor);
}

struct Vec16u8 { std::array<uint8_t, 16> lanes{}; };

static Vec16u8 eval_vector(const Vec16u8& a, const Vec16u8& b, OptMode mode) {
    Vec16u8 out;
    for (std::size_t i = 0; i < 16; ++i)
        out.lanes[i] = lower_expr(a.lanes[i], b.lanes[i], 3, mode);
    return out;
}

int main() {
    uint32_t wrong = 0, match = 0, avg2 = 0, fixed_wrong = 0, magic_wrong = 0;
    for (uint32_t a = 0; a < 256; ++a) {
        for (uint32_t b = 0; b < 256; ++b) {
            auto ua = static_cast<uint8_t>(a), ub = static_cast<uint8_t>(b);
            uint8_t ref = div3_reference(ua, ub);
            uint8_t bug = lower_expr(ua, ub, 3, OptMode::BUGGY_MODEL);
            if (bug != ref) ++wrong; else ++match;
            if (bug == pavgb_scalar(ua, ub)) ++avg2;
            if (lower_expr(ua, ub, 3, OptMode::FIXED_PEEPHOLE) != ref) ++fixed_wrong;
            if (div3_magic(ua, ub) != ref) ++magic_wrong;
        }
    }

    Vec16u8 va{}, vb{};
    for (std::size_t i = 0; i < 16; ++i) {
        va.lanes[i] = static_cast<uint8_t>(i * 10);
        vb.lanes[i] = static_cast<uint8_t>(19 + i * 3);
    }
    Vec16u8 golden = eval_vector(va, vb, OptMode::FIXED_PEEPHOLE);
    bool rejects = eval_vector(va, vb, OptMode::BUGGY_MODEL).lanes != golden.lanes;

    int b10 = lower_expr(10, 19, 3, OptMode::BUGGY_MODEL);
    int f10 = lower_expr(10, 19, 3, OptMode::FIXED_PEEPHOLE);
    std::cout << "f(10,19) buggy=" << b10 << " fixed=" << f10 << "\n"
              << "wrong=" << wrong << " match=" << match << " avg2=" << avg2
              << " fixed_wrong=" << fixed_wrong << " magic_wrong=" << magic_wrong << "\n";

    // Explicit check, so -DNDEBUG cannot disable it
    bool ok = wrong == 65532 && match == 4 && avg2 == 65536 && fixed_wrong == 0 &&
              magic_wrong == 0 && b10 == 15 && f10 == 10 && rejects;
    std::cout << (ok ? "ALL CHECKS PASSED\n" : "CHECK FAILED\n");
    return ok ? 0 : 1;
}
