// escalar/operacoes.cpp -- Alisson Ferreira
//
// ct_memcmp, trim e busca -- paths escalares.
// Os paths SIMD ficam em sse42/ e avx2/; o despachante em despacho.cpp.

#include "../chatbot.hpp"
#include <cstring>

namespace chatbot::escalar {

// comparação tempo-constante; asm volatile impede DCE do acúmulo
__attribute__((noinline))
int comparar_ct(const void* __restrict__ a,
                const void* __restrict__ b,
                std::size_t n) noexcept
{
    const auto* pa = static_cast<const unsigned char*>(a);
    const auto* pb = static_cast<const unsigned char*>(b);
    unsigned long long diff = 0;
    for (std::size_t i = 0; i < n; ++i) {
        diff |= (unsigned long long)(pa[i] ^ pb[i]);
        // barreira: impede o otimizador de transformar isso em early-exit
        asm volatile("" : "+r"(diff));
    }
    return diff != 0;
}

// trim escalar -- branchless no inner loop usando tabela de lookup
static constexpr bool _tabela_ws[256] = {
    // 0x00-0x08
    false,false,false,false,false,false,false,false,false,
    true,  // 0x09 tab
    true,  // 0x0a LF
    false,false,
    true,  // 0x0d CR
    false,false,
    // 0x10-0x1f
    false,false,false,false,false,false,false,false,
    false,false,false,false,false,false,false,false,
    true,  // 0x20 espaço
    // resto tudo false -- o compilador vai gerar o array zerado
};

std::size_t remover_espacos(char* buf, std::size_t tam) noexcept {
    if (__builtin_expect(tam == 0, 0)) return 0;

    std::size_t ini = 0;
    while (ini < tam && _tabela_ws[(unsigned char)buf[ini]])
        ++ini;

    if (__builtin_expect(ini == tam, 0)) {
        buf[0] = '\0';
        return 0;
    }

    std::size_t fim = tam - 1;
    while (fim > ini && _tabela_ws[(unsigned char)buf[fim]])
        --fim;

    const std::size_t novo = fim - ini + 1;
    if (ini) __builtin_memmove(buf, buf + ini, novo);
    buf[novo] = '\0';
    return novo;
}

// busca escalar -- Two-Way Lite: filtra no primeiro byte, depois memcmp
std::size_t buscar(const char* texto,  std::size_t ttam,
                   const char* padrao, std::size_t ptam) noexcept
{
    if (__builtin_expect(ptam == 0 || ptam > ttam, 0))
        return SIZE_MAX;

    const std::size_t limite = ttam - ptam;
    const unsigned char c0   = (unsigned char)padrao[0];

    // prefetch agressivo pro haystack
    __builtin_prefetch(texto, 0, 1);

    std::size_t i = 0;
    while (i <= limite) {
        // memchr dá skip mais rápido que loop explícito pro primeiro byte
        const void* hit = __builtin_memchr(texto + i, c0, limite - i + 1);
        if (!hit) break;

        i = (const char*)hit - texto;
        if (__builtin_memcmp(texto + i, padrao, ptam) == 0)
            return i;
        ++i;
    }
    return SIZE_MAX;
}

} // namespace chatbot::escalar
