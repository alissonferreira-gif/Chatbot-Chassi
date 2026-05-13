// avx2/operacoes_avx2.cpp -- Alisson Ferreira
//
// Compilado com -mavx2 isolado.
// busca usa ymm pra comparar 32 bytes/iter com movemask.
// trim usa ymm pra varrer ws em lote dos dois lados.

#include "../chatbot.hpp"
#include <immintrin.h>  // AVX2
#include <cstring>

namespace chatbot::avx2 {

// ---------------------------------------------------------
// trim AVX2 -- 32 bytes/iter, movemask pra achar borda
// ---------------------------------------------------------
std::size_t remover_espacos(char* buf, std::size_t tam) noexcept {
    if (__builtin_expect(tam == 0, 0)) return 0;

    // ws mask: 0x20 espaço, 0x09 tab, 0x0a LF, 0x0d CR
    // Técnica: (c - 1) < 0x20 captura 0x01..0x1f + testa 0x20 separado
    const __m256i sp   = _mm256_set1_epi8(0x20);
    const __m256i tab  = _mm256_set1_epi8(0x09);
    const __m256i lf   = _mm256_set1_epi8(0x0a);
    const __m256i cr   = _mm256_set1_epi8(0x0d);

    auto eh_ws_avx2 = [&](__m256i v) -> uint32_t {
        __m256i m = _mm256_or_si256(
                        _mm256_or_si256(_mm256_cmpeq_epi8(v, sp),
                                        _mm256_cmpeq_epi8(v, tab)),
                        _mm256_or_si256(_mm256_cmpeq_epi8(v, lf),
                                        _mm256_cmpeq_epi8(v, cr)));
        return (uint32_t)_mm256_movemask_epi8(m);
    };

    std::size_t ini = 0;
    while (ini + 32 <= tam) {
        __m256i bloco = _mm256_loadu_si256((const __m256i*)(buf + ini));
        uint32_t msk  = eh_ws_avx2(bloco);
        // bits 0= primeiro byte; ~msk tem os não-ws
        uint32_t nao_ws = ~msk;
        if (nao_ws) {
            ini += (std::size_t)__builtin_ctz(nao_ws);
            goto fim_ini;
        }
        ini += 32;
    }
    while (ini < tam && (buf[ini] == 0x20 || buf[ini] == 0x09 ||
                         buf[ini] == 0x0a || buf[ini] == 0x0d))
        ++ini;
fim_ini:
    if (__builtin_expect(ini == tam, 0)) { buf[0] = '\0'; return 0; }

    std::size_t fim = tam - 1;
    // varredura direita escalar -- não vale o custo de outro loop avx2 p/ trail
    while (fim > ini && (buf[fim] == 0x20 || buf[fim] == 0x09 ||
                         buf[fim] == 0x0a || buf[fim] == 0x0d))
        --fim;

    const std::size_t novo = fim - ini + 1;
    if (ini) __builtin_memmove(buf, buf + ini, novo);
    buf[novo] = '\0';
    return novo;
}

// ---------------------------------------------------------
// busca AVX2 -- 32 bytes/iter, movemask de comparação do primeiro byte,
//               depois memcmp pra confirmar
// ---------------------------------------------------------
std::size_t buscar(const char* texto,  std::size_t ttam,
                   const char* padrao, std::size_t ptam) noexcept
{
    if (__builtin_expect(ptam == 0 || ptam > ttam, 0))
        return SIZE_MAX;

    const std::size_t limite = ttam - ptam;
    const __m256i c0v = _mm256_set1_epi8((char)padrao[0]);

    std::size_t i = 0;
    while (i + 32 <= ttam) {
        __m256i bloco = _mm256_loadu_si256((const __m256i*)(texto + i));
        uint32_t hits = (uint32_t)_mm256_movemask_epi8(
                            _mm256_cmpeq_epi8(bloco, c0v));

        while (hits) {
            unsigned off = (unsigned)__builtin_ctz(hits);
            std::size_t pos = i + off;
            if (pos > limite) return SIZE_MAX;
            if (__builtin_memcmp(texto + pos, padrao, ptam) == 0)
                return pos;
            hits &= hits - 1;  // limpa bit mais baixo
        }
        i += 32;
    }

    // cauda escalar
    while (i <= limite) {
        if ((unsigned char)texto[i] == (unsigned char)padrao[0]) {
            if (__builtin_memcmp(texto + i, padrao, ptam) == 0)
                return i;
        }
        ++i;
    }
    return SIZE_MAX;
}

} // namespace chatbot::avx2
