// bench/bench.cpp -- Alisson Ferreira
//
// Benchmark de throughput e latência.
// Compila com -O2 -march=native; roda standalone sem Google Benchmark.

#include "../src/chatbot.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <functional>
#include <algorithm>
#include <numeric>

// -- utilidades de tempo --------------------------------------------------

static inline uint64_t rdtsc() noexcept {
    uint32_t lo, hi;
    asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

static double agora_ns() noexcept {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

// -- runner genérico -------------------------------------------------------

struct ResultadoBench {
    double throughput_gb_s;
    double latencia_ns;
    double mediana_ciclos;
};

template<typename Fn>
ResultadoBench medir(const char* nome, std::size_t bytes_por_iter,
                     int warmup, int iters, Fn fn)
{
    // aquece ICache e branch predictor
    for (int i = 0; i < warmup; ++i) fn();

    std::vector<double> tempos_ns(iters);
    std::vector<uint64_t> ciclos(iters);

    for (int i = 0; i < iters; ++i) {
        uint64_t c0 = rdtsc();
        double   t0 = agora_ns();
        fn();
        double   t1 = agora_ns();
        uint64_t c1 = rdtsc();
        tempos_ns[i] = t1 - t0;
        ciclos[i]    = c1 - c0;
    }

    std::sort(tempos_ns.begin(), tempos_ns.end());
    std::sort(ciclos.begin(),    ciclos.end());

    double mediana_ns  = tempos_ns[iters / 2];
    double mediana_cyc = (double)ciclos[iters / 2];
    double tp_gbs      = (bytes_por_iter / 1e9) / (mediana_ns / 1e9);

    printf("  %-40s  throughput: %6.2f GB/s  latencia: %7.1f ns  ciclos: %7.0f\n",
           nome, tp_gbs, mediana_ns, mediana_cyc);

    return { tp_gbs, mediana_ns, mediana_cyc };
}

// -- benchmarks ------------------------------------------------------------

static void bench_embaralhamento() {
    printf("\n[embaralhar / wyhash]\n");
    const int W = 200, N = 2000;

    for (std::size_t tam : { 8UL, 64UL, 256UL, 4096UL, 65536UL }) {
        std::vector<char> buf(tam);
        for (auto& c : buf) c = (char)(rand() & 0xff);

        char label[64];
        snprintf(label, sizeof(label), "wyhash %zu bytes", tam);
        medir(label, tam, W, N, [&]{
            volatile auto r = chatbot::embaralhar(buf.data(), tam);
            (void)r;
        });
    }
}

static void bench_trim() {
    printf("\n[remover_espacos -- despacho automatico: %s]\n",
           chatbot::detectar_cpu().avx2  ? "AVX2"  :
           chatbot::detectar_cpu().sse42 ? "SSE4.2" : "escalar");
    const int W = 200, N = 2000;

    for (std::size_t tam : { 16UL, 64UL, 256UL, 1024UL, 16384UL }) {
        std::vector<char> original(tam + 32);
        // padding de espacos nos dois lados
        std::size_t pad = std::min(tam / 4, (std::size_t)64);
        memset(original.data(), ' ', pad);
        for (std::size_t i = pad; i < tam - pad; ++i)
            original[i] = 'A' + (i % 26);
        memset(original.data() + tam - pad, ' ', pad);
        original[tam] = '\0';

        std::vector<char> buf(original.size());

        char label[64];
        snprintf(label, sizeof(label), "trim %zu bytes", tam);
        medir(label, tam, W, N, [&]{
            memcpy(buf.data(), original.data(), tam);
            volatile auto r = chatbot::remover_espacos(buf.data(), tam);
            (void)r;
        });
    }
}

static void bench_busca() {
    printf("\n[buscar -- despacho automatico]\n");
    const int W = 200, N = 2000;

    for (std::size_t tam : { 64UL, 256UL, 4096UL, 65536UL }) {
        std::vector<char> hay(tam, 'A');
        // needle no final para estressar o loop
        const char* needle = "ALVO";
        std::size_t nlen   = 4;
        memcpy(hay.data() + tam - nlen, needle, nlen);

        char label[64];
        snprintf(label, sizeof(label), "busca needle-final %zu bytes", tam);
        medir(label, tam, W, N, [&]{
            volatile auto r = chatbot::buscar(hay.data(), tam, needle, nlen);
            (void)r;
        });
    }

    // needle não existe -- pior caso
    for (std::size_t tam : { 4096UL, 65536UL }) {
        std::vector<char> hay(tam, 'B');
        const char* needle = "ALVO";
        std::size_t nlen   = 4;

        char label[64];
        snprintf(label, sizeof(label), "busca pior-caso %zu bytes", tam);
        medir(label, tam, W, N, [&]{
            volatile auto r = chatbot::buscar(hay.data(), tam, needle, nlen);
            (void)r;
        });
    }
}

static void bench_ct_memcmp() {
    printf("\n[comparar_ct -- escalar obrigatorio (side-channel)]\n");
    const int W = 200, N = 2000;

    for (std::size_t tam : { 16UL, 32UL, 64UL, 256UL }) {
        std::vector<char> a(tam, 0xAA), b(tam, 0xAA);

        char label[64];
        snprintf(label, sizeof(label), "ct_memcmp %zu bytes", tam);
        medir(label, tam, W, N, [&]{
            volatile auto r = chatbot::comparar_ct(a.data(), b.data(), tam);
            (void)r;
        });
    }
}

// -------------------------------------------------------------------------

int main() {
    srand(0x1337c0de);
    auto c = chatbot::detectar_cpu();

    printf("================================\n");
    printf("  chatbot -- benchmarks\n");
    printf("  CPU: SSE4.2=%s  AVX2=%s\n",
           c.sse42 ? "sim" : "nao", c.avx2 ? "sim" : "nao");
    printf("  Alisson Ferreira\n");
    printf("================================\n");

    bench_embaralhamento();
    bench_trim();
    bench_busca();
    bench_ct_memcmp();

    printf("\n================================\n");
    return 0;
}
