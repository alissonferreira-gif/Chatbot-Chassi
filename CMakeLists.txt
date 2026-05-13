# CMakeLists.txt -- Alisson Ferreira
# chatbot -- biblioteca low-level de processamento de strings

cmake_minimum_required(VERSION 3.20)
project(chatbot LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -- opções de build ---------------------------------------------------------

option(CHATBOT_NATIVE    "Compilar com -march=native"              ON)
option(CHATBOT_LTO       "Link-time optimization"                  ON)
option(CHATBOT_PGO_GEN   "Gerar dados para PGO (etapa 1)"         OFF)
option(CHATBOT_PGO_USE   "Usar dados PGO coletados (etapa 2)"     OFF)
option(CHATBOT_SANITIZE  "Habilitar ASan+UBSan (Debug)"           OFF)
option(CHATBOT_BENCH     "Compilar benchmarks"                     ON)

# -- flags base --------------------------------------------------------------

add_compile_options(
    -Wall -Wextra -Wshadow -Wnull-dereference
    -Wno-unused-parameter
    -fno-strict-aliasing
)

if(CHATBOT_NATIVE)
    add_compile_options(-march=native -mtune=native)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3 -fomit-frame-pointer -funroll-loops)
    add_link_options(-O3)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-O0 -g3 -fno-omit-frame-pointer)
endif()

if(CHATBOT_LTO AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

if(CHATBOT_PGO_GEN)
    add_compile_options(-fprofile-generate)
    add_link_options(-fprofile-generate)
endif()

if(CHATBOT_PGO_USE)
    add_compile_options(-fprofile-use -fprofile-correction)
    add_link_options(-fprofile-use)
endif()

if(CHATBOT_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# -- biblioteca principal ----------------------------------------------------

add_library(chatbot STATIC
    src/escalar/embaralhamento.cpp
    src/escalar/operacoes.cpp
    src/sse42/operacoes_sse42.cpp
    src/avx2/operacoes_avx2.cpp
    src/despacho.cpp
)

target_include_directories(chatbot PUBLIC src)

# flags SIMD isoladas por unidade -- não contamina o resto
set_source_files_properties(src/sse42/operacoes_sse42.cpp
    PROPERTIES COMPILE_OPTIONS "-msse4.2")
set_source_files_properties(src/avx2/operacoes_avx2.cpp
    PROPERTIES COMPILE_OPTIONS "-mavx2")

# -- testes ------------------------------------------------------------------

add_executable(chatbot_testes testes/principal.cpp)
target_link_libraries(chatbot_testes PRIVATE chatbot)

enable_testing()
add_test(NAME suite COMMAND chatbot_testes)

# -- benchmarks --------------------------------------------------------------

if(CHATBOT_BENCH)
    add_executable(chatbot_bench bench/bench.cpp)
    target_link_libraries(chatbot_bench PRIVATE chatbot)
    # rdtsc precisa de -O2 pra não ter ruído de spill
    target_compile_options(chatbot_bench PRIVATE -O2)
endif()

# -- sumário de build --------------------------------------------------------

message(STATUS "chatbot ${PROJECT_VERSION}")
message(STATUS "  native  : ${CHATBOT_NATIVE}")
message(STATUS "  LTO     : ${CHATBOT_LTO}")
message(STATUS "  PGO-gen : ${CHATBOT_PGO_GEN}")
message(STATUS "  PGO-use : ${CHATBOT_PGO_USE}")
message(STATUS "  sanitize: ${CHATBOT_SANITIZE}")
message(STATUS "  bench   : ${CHATBOT_BENCH}")
