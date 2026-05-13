// testes/principal.cpp -- Alisson Ferreira

#include "../src/chatbot.hpp"
#include <cstdio>
#include <cstring>
#include <cassert>
#include <string>

static int acertos = 0, falhas = 0;

#define VERIFICA(cond, descricao) \
    do { \
        if (cond) { printf("  [OK]   %s\n", descricao); ++acertos; } \
        else      { printf("  [FAIL] %s\n", descricao); ++falhas;  } \
    } while(0)

// ------------------------------------------------------------------
static void testar_embaralhamento() {
    printf("\n=== embaralhar (wyhash) ===\n");

    uint64_t h0 = chatbot::embaralhar("", 0);
    VERIFICA(h0 != 0, "string vazia nao eh zero (wyhash diferente de FNV)");

    uint64_t h1 = chatbot::embaralhar("ola", 3);
    uint64_t h2 = chatbot::embaralhar("ola", 3);
    VERIFICA(h1 == h2, "determinismo");

    uint64_t h3 = chatbot::embaralhar("mundo", 5);
    VERIFICA(h1 != h3, "inputs distintos, hashes distintos");

    uint64_t h4 = chatbot::embaralhar("ola", 2);
    VERIFICA(h1 != h4, "tamanhos distintos, hashes distintos");

    // semente diferente muda o hash
    uint64_t hs1 = chatbot::embaralhar("teste", 5, 0);
    uint64_t hs2 = chatbot::embaralhar("teste", 5, 42);
    VERIFICA(hs1 != hs2, "sementes distintas, hashes distintos");

    // 9 bytes (cobre caminho intermediário do wyhash)
    uint64_t ha = chatbot::embaralhar("123456789", 9);
    uint64_t hb = chatbot::embaralhar("123456789", 9);
    VERIFICA(ha == hb, "9 bytes deterministico");
    VERIFICA(ha != chatbot::embaralhar("12345678x", 9), "diferenca no ultimo byte");

    // buffer grande (cobre loop >48 bytes)
    char grande[128];
    memset(grande, 'A', sizeof(grande));
    uint64_t hg1 = chatbot::embaralhar(grande, sizeof(grande));
    uint64_t hg2 = chatbot::embaralhar(grande, sizeof(grande));
    VERIFICA(hg1 == hg2, "128 bytes deterministico");
    grande[64] ^= 1;
    VERIFICA(hg1 != chatbot::embaralhar(grande, sizeof(grande)), "1 bit flip detectado em 128 bytes");
}

// ------------------------------------------------------------------
static void testar_comparar_ct() {
    printf("\n=== comparar_ct ===\n");

    const char a[] = "tokenultrasecreto";
    const char b[] = "tokenultrasecreto";
    const char c[] = "tokenultrasecrEto";

    VERIFICA(chatbot::comparar_ct(a, b, sizeof(a)) == 0, "buffers iguais -> 0");
    VERIFICA(chatbot::comparar_ct(a, c, sizeof(a)) != 0, "buffers diferentes -> != 0");
    VERIFICA(chatbot::comparar_ct(a, a, 0)         == 0, "tamanho 0 -> 0");

    unsigned char x = 0xDE, y = 0xDE, z = 0xAD;
    VERIFICA(chatbot::comparar_ct(&x, &y, 1) == 0, "1 byte igual");
    VERIFICA(chatbot::comparar_ct(&x, &z, 1) != 0, "1 byte diferente");

    // todos bytes distintos
    const char s1[] = "AAAAAAAAAA";
    const char s2[] = "BBBBBBBBBB";
    VERIFICA(chatbot::comparar_ct(s1, s2, 10) != 0, "todos bytes diferentes");
}

// ------------------------------------------------------------------
static void testar_remover_espacos() {
    printf("\n=== remover_espacos ===\n");

    auto trim = [](const char* s) -> std::pair<std::string, std::size_t> {
        char buf[512];
        strncpy(buf, s, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        std::size_t tam  = strlen(buf);
        std::size_t novo = chatbot::remover_espacos(buf, tam);
        return { std::string(buf, novo), novo };
    };

    auto [r1,l1] = trim("  ola mundo  ");
    VERIFICA(r1 == "ola mundo" && l1 == 9, "espacos nos dois lados");

    auto [r2,l2] = trim("sem_espacos");
    VERIFICA(r2 == "sem_espacos" && l2 == 11, "sem mudanca");

    auto [r3,l3] = trim("   \t\r\n   ");
    VERIFICA(r3.empty() && l3 == 0, "so whitespace -> vazio");

    auto [r4,l4] = trim("");
    VERIFICA(r4.empty() && l4 == 0, "string vazia");

    auto [r5,l5] = trim("\t\r\nola\t\r\n");
    VERIFICA(r5 == "ola" && l5 == 3, "tab CR LF dos dois lados");

    auto [r6,l6] = trim("  oi la  ");
    VERIFICA(r6 == "oi la" && l6 == 5, "espaco interno preservado");

    auto [r7,l7] = trim("x");
    VERIFICA(r7 == "x" && l7 == 1, "1 char sem espaco");

    auto [r8,l8] = trim(" x");
    VERIFICA(r8 == "x" && l8 == 1, "espaco so esquerda");

    auto [r9,l9] = trim("x ");
    VERIFICA(r9 == "x" && l9 == 1, "espaco so direita");

    // buffer grande com whitespace extenso
    char gigante[256];
    memset(gigante, ' ', 100);
    memcpy(gigante + 100, "conteudo", 8);
    memset(gigante + 108, ' ', 100);
    gigante[208] = '\0';
    std::size_t gn = chatbot::remover_espacos(gigante, 208);
    VERIFICA(gn == 8 && strncmp(gigante, "conteudo", 8) == 0, "trim em buffer grande (>32 bytes ws)");
}

// ------------------------------------------------------------------
static void testar_buscar() {
    printf("\n=== buscar ===\n");

    auto busca = [](const char* t, const char* p) -> std::size_t {
        return chatbot::buscar(t, strlen(t), p, strlen(p));
    };

    VERIFICA(busca("ola mundo", "mundo")  == 4,        "acha no final");
    VERIFICA(busca("ola mundo", "ola")    == 0,        "acha no inicio");
    VERIFICA(busca("ola mundo", "a mu")   == 2,        "acha no meio");
    VERIFICA(busca("ola mundo", "xyz")    == SIZE_MAX, "nao existe");
    VERIFICA(busca("aaaaab",    "aaab")   == 2,        "primeiro byte repete");
    VERIFICA(busca("abc",       "abcd")   == SIZE_MAX, "needle maior que haystack");
    VERIFICA(busca("abc",       "abc")    == 0,        "needle == haystack completo");
    VERIFICA(busca("a",         "a")      == 0,        "1 char, achou");
    VERIFICA(busca("a",         "b")      == SIZE_MAX, "1 char, nao achou");
    VERIFICA(chatbot::buscar("ola", 3, "", 0) == SIZE_MAX, "needle vazia -> nao achou");
    VERIFICA(busca("", "x")              == SIZE_MAX, "haystack vazio");

    // buffer grande -- garante que o loop AVX2/SSE4.2 funciona
    char texto[256];
    memset(texto, 'A', sizeof(texto) - 6);
    memcpy(texto + 200, "ALVO!", 5);
    texto[205] = '\0';
    VERIFICA(chatbot::buscar(texto, 205, "ALVO!", 5) == 200, "busca em buffer grande (>32 bytes)");
}

// ------------------------------------------------------------------
static void testar_cpu() {
    printf("\n=== detectar_cpu ===\n");
    auto c = chatbot::detectar_cpu();
    printf("  SSE4.2: %s\n", c.sse42 ? "sim" : "nao");
    printf("  AVX2:   %s\n", c.avx2  ? "sim" : "nao");
    // não dá pra VERIFICA -- depende do hardware; só exibe
}

// ------------------------------------------------------------------
int main() {
    const char* modo;
#if defined(__AVX2__)
    modo = "AVX2 (forcado em compilacao)";
#elif defined(__SSE4_2__)
    modo = "SSE4.2 (forcado em compilacao)";
#else
    modo = "escalar + despacho runtime";
#endif

    printf("================================\n");
    printf("  chatbot -- suite de testes\n");
    printf("  modo build: %s\n", modo);
    printf("  Alisson Ferreira\n");
    printf("================================\n");

    testar_embaralhamento();
    testar_comparar_ct();
    testar_remover_espacos();
    testar_buscar();
    testar_cpu();

    printf("\n================================\n");
    printf("  %d ok, %d falhou\n", acertos, falhas);
    printf("================================\n");

    return falhas == 0 ? 0 : 1;
}
