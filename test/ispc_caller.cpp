#include <cstdint>
#include <cstdio>
#include <vector>
#include "repro.h"

int main() {
    std::vector<uint8_t> a(65536), b(65536), out(65536);
    for (int i = 0; i < 65536; ++i) {
        a[i] = static_cast<uint8_t>(i >> 8);
        b[i] = static_cast<uint8_t>(i & 255);
    }
    auto check = [&](const char *name, auto fn) {
        fn(a.data(), b.data(), out.data(), 65536);
        int wrong = 0;
        for (int i = 0; i < 65536; ++i)
            wrong += out[i] != static_cast<uint8_t>((a[i] + b[i] + 1) / 3);
        std::printf("%s: %d wrong of 65536\n", name, wrong);
        return wrong;
    };
    int bad = check("buggy", ispc::compute_div3_buggy);
    bad += check("reference", ispc::compute_div3_reference);
    return bad ? 1 : 0;
}
