#pragma once
// chatbot.hpp -- Alisson Ferreira
// interface pública; inclua só isso nos consumidores

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace chatbot {

// embaralhamento rápido (wyhash) -- não criptográfico
uint64_t embaralhar(const void* dados, std::size_t tam, uint64_t semente = 0) noexcept;

// comparação tempo-constante; retorna 0 se igual
int comparar_ct(const void* a, const void* b, std::size_t n) noexcept;

// trim in-place; retorna novo tamanho; buf[ret] == '\0'
std::size_t remover_espacos(char* buf, std::size_t tam) noexcept;

// busca substring; retorna offset ou SIZE_MAX se não achou
std::size_t buscar(const char* texto,  std::size_t ttam,
                   const char* padrao, std::size_t ptam) noexcept;

// conveniências para std::string_view
inline uint64_t embaralhar(std::string_view s, uint64_t seed = 0) noexcept {
    return embaralhar(s.data(), s.size(), seed);
}
inline std::size_t buscar(std::string_view texto, std::string_view padrao) noexcept {
    return buscar(texto.data(), texto.size(), padrao.data(), padrao.size());
}

// capacidades detectadas em runtime
struct CapsulaCPU {
    bool sse42  : 1;
    bool avx2   : 1;
};
CapsulaCPU detectar_cpu() noexcept;

} // namespace chatbot
