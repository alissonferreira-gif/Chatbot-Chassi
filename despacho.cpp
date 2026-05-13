// despacho.cpp -- Alisson Ferreira
//
// Seleciona path ótimo uma vez em startup; depois pointer indireto.

#include "chatbot.hpp"
#include "cpu.hpp"
#include <cstddef>

namespace chatbot::escalar {
    int         comparar_ct(const void*, const void*, std::size_t) noexcept;
    std::size_t remover_espacos(char*, std::size_t) noexcept;
    std::size_t buscar(const char*, std::size_t, const char*, std::size_t) noexcept;
}
namespace chatbot::sse42 {
    std::size_t remover_espacos(char*, std::size_t) noexcept;
    std::size_t buscar(const char*, std::size_t, const char*, std::size_t) noexcept;
}
namespace chatbot::avx2 {
    std::size_t remover_espacos(char*, std::size_t) noexcept;
    std::size_t buscar(const char*, std::size_t, const char*, std::size_t) noexcept;
}

namespace {
using fn_trim  = std::size_t(*)(char*, std::size_t) noexcept;
using fn_busca = std::size_t(*)(const char*, std::size_t, const char*, std::size_t) noexcept;

struct Despachante { fn_trim trim; fn_busca busca; };

[[gnu::cold]]
static Despachante _init() noexcept {
    const auto& c = chatbot::interno::cpu();
    if (c.avx2)  return { chatbot::avx2::remover_espacos,   chatbot::avx2::buscar  };
    if (c.sse42) return { chatbot::sse42::remover_espacos,  chatbot::sse42::buscar  };
    return             { chatbot::escalar::remover_espacos, chatbot::escalar::buscar };
}

static const Despachante g_desp = _init();
} // namespace

namespace chatbot {

CapsulaCPU detectar_cpu() noexcept { return interno::cpu(); }

// ct_memcmp: sem SIMD -- side-channel requer execução byte-a-byte
int comparar_ct(const void* a, const void* b, std::size_t n) noexcept {
    return escalar::comparar_ct(a, b, n);
}

std::size_t remover_espacos(char* buf, std::size_t tam) noexcept {
    return g_desp.trim(buf, tam);
}

std::size_t buscar(const char* texto,  std::size_t ttam,
                   const char* padrao, std::size_t ptam) noexcept {
    return g_desp.busca(texto, ttam, padrao, ptam);
}

} // namespace chatbot
