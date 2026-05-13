// escalar/embaralhamento.cpp -- Alisson Ferreira
//
// wyhash v4 -- Dominic. Domínio público. Adaptado pro projeto.

#include "../chatbot.hpp"
#include <cstdint>
#include <cstddef>

namespace {

[[gnu::always_inline]]
static inline uint64_t wymix(uint64_t a, uint64_t b) noexcept {
    __uint128_t r = (__uint128_t)a * b;
    return (uint64_t)(r >> 64) ^ (uint64_t)r;
}
[[gnu::always_inline]]
static inline uint64_t wyr8(const uint8_t* p) noexcept {
    uint64_t v; __builtin_memcpy(&v, p, 8); return v;
}
[[gnu::always_inline]]
static inline uint64_t wyr4(const uint8_t* p) noexcept {
    uint32_t v; __builtin_memcpy(&v, p, 4); return v;
}
[[gnu::always_inline]]
static inline uint64_t wyr3(const uint8_t* p, std::size_t k) noexcept {
    return ((uint64_t)p[0] << 16) | ((uint64_t)p[k >> 1] << 8) | p[k - 1];
}

static constexpr uint64_t WS0 = 0x2d358dccaa6c78a5ULL;
static constexpr uint64_t WS1 = 0x8bb84b93962eacc9ULL;
static constexpr uint64_t WS2 = 0x4b33a62ed433d4a3ULL;
static constexpr uint64_t WS3 = 0x4d5a2da51de1aa47ULL;

uint64_t wyhash(const void* key, std::size_t tam, uint64_t seed) noexcept {
    const uint8_t* p = (const uint8_t*)key;
    seed ^= wymix(seed ^ WS0, WS1);
    uint64_t a, b;

    if (__builtin_expect(tam <= 16, 1)) {
        if (tam >= 4) {
            a = (wyr4(p) << 32) | wyr4(p + ((tam >> 3) << 2));
            b = (wyr4(p + tam - 4) << 32) | wyr4(p + tam - 4 - ((tam >> 3) << 2));
        } else if (tam > 0) {
            a = wyr3(p, tam); b = 0;
        } else {
            a = b = 0;
        }
    } else {
        std::size_t i = tam;
        if (__builtin_expect(i > 48, 0)) {
            uint64_t s1 = seed, s2 = seed;
            do {
                seed = wymix(wyr8(p)      ^ WS1, wyr8(p + 8)  ^ seed);
                s1   = wymix(wyr8(p + 16) ^ WS2, wyr8(p + 24) ^ s1);
                s2   = wymix(wyr8(p + 32) ^ WS3, wyr8(p + 40) ^ s2);
                p += 48; i -= 48;
            } while (__builtin_expect(i > 48, 1));
            seed ^= s1 ^ s2;
        }
        while (__builtin_expect(i > 16, 0)) {
            seed = wymix(wyr8(p) ^ WS1, wyr8(p + 8) ^ seed);
            i -= 16; p += 16;
        }
        a = wyr8(p + i - 16);
        b = wyr8(p + i - 8);
    }
    a ^= WS1; b ^= seed;
    wymix(a, b);
    return wymix(a ^ WS0 ^ tam, b ^ WS1);
}

} // namespace

namespace chatbot {
uint64_t embaralhar(const void* dados, std::size_t tam, uint64_t semente) noexcept {
    return wyhash(dados, tam, semente);
}
} // namespace chatbot
