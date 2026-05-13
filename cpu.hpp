// cpu.hpp -- Alisson Ferreira
// cpuid em runtime; sem dependência externa

#pragma once
#include "chatbot.hpp"
#include <cpuid.h>

namespace chatbot::interno {

[[gnu::cold]]
inline CapsulaCPU _detectar() noexcept {
    CapsulaCPU c{};
    unsigned a, b, d, cx;

    if (__get_cpuid(1, &a, &b, &cx, &d)) {
        c.sse42 = (cx >> 20) & 1;
    }
    if (__get_cpuid_count(7, 0, &a, &b, &cx, &d)) {
        c.avx2 = (b >> 5) & 1;
    }
    return c;
}

inline const CapsulaCPU& cpu() noexcept {
    static const CapsulaCPU cap = _detectar();
    return cap;
}

} // namespace chatbot::interno
