// sse42/operacoes_sse42.cpp -- Alisson Ferreira
//
// Compilado com -msse4.2 isolado.
// trim: movemask pra detectar borda ws.
// busca: PCMPESTRI com needle <= 16 bytes, fallback escalar p/ needles maiores.

#include "../chatbot.hpp"
#include <nmmintrin.h>
#include <cstring>

namespace chatbot::escalar {
    std::size_t buscar(const char*, std::size_t, const char*, std::size_t) noexcept;
}

namespace chatbot::sse42 {

std::size_t remover_espacos(char* buf, std::size_t tam) noexcept {
    if (__builtin_expect(tam == 0, 0)) return 0;

    const __m128i ws = _mm_set_epi8(0,0,0,0,0,0,0,0,0,0,0,0,
                                    0x20, 0x0d, 0x0a, 0x09);
    std::size_t ini = 0;

    while (ini + 16 <= tam) {
        __m128i bloco = _mm_loadu_si128((const __m128i*)(buf + ini));
        int idx = _mm_cmpistri(ws, bloco,
                    _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ANY |
                    _SIDD_NEGATIVE_POLARITY | _SIDD_LEAST_SIGNIFICANT);
        ini += (std::size_t)idx;
        if (idx < 16) goto fim_ini;
    }
    while (ini < tam && (buf[ini] == 0x20 || buf[ini] == 0x09 ||
                         buf[ini] == 0x0a || buf[ini] == 0x0d))
        ++ini;

fim_ini:
    if (__builtin_expect(ini == tam, 0)) { buf[0] = '\0'; return 0; }

    std::size_t fim = tam - 1;
    while (fim > ini && (buf[fim] == 0x20 || buf[fim] == 0x09 ||
                         buf[fim] == 0x0a || buf[fim] == 0x0d))
        --fim;

    const std::size_t novo = fim - ini + 1;
    if (ini) __builtin_memmove(buf, buf + ini, novo);
    buf[novo] = '\0';
    return novo;
}

std::size_t buscar(const char* texto,  std::size_t ttam,
                   const char* padrao, std::size_t ptam) noexcept
{
    if (__builtin_expect(ptam == 0 || ptam > ttam, 0)) return SIZE_MAX;

    // needle > 16 bytes: escalar
    if (__builtin_expect(ptam > 16, 0))
        return escalar::buscar(texto, ttam, padrao, ptam);

    const int nlen   = (int)ptam;
    __m128i needle   = _mm_loadu_si128((const __m128i*)padrao);
    const std::size_t limite = ttam - ptam;
    std::size_t i = 0;

    while (i + 16 <= ttam) {
        __m128i bloco = _mm_loadu_si128((const __m128i*)(texto + i));
        int idx = _mm_cmpestri(needle, nlen, bloco, 16,
                    _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ORDERED |
                    _SIDD_LEAST_SIGNIFICANT);
        if (idx < 16) {
            std::size_t pos = i + (std::size_t)idx;
            if (pos <= limite) return pos;
        }
        i += 16;
    }
    if (i <= limite) {
        int restante = (int)(ttam - i);
        __m128i cauda = _mm_loadu_si128((const __m128i*)(texto + i));
        int idx = _mm_cmpestri(needle, nlen, cauda, restante,
                    _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ORDERED |
                    _SIDD_LEAST_SIGNIFICANT);
        if (idx < restante) {
            std::size_t pos = i + (std::size_t)idx;
            if (pos <= limite) return pos;
        }
    }
    return SIZE_MAX;
}

} // namespace chatbot::sse42
