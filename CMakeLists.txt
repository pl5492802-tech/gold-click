cmake_minimum_required(VERSION 3.25)
project(default C ASM)
set(SRC ${CMAKE_CURRENT_SOURCE_DIR})
set(MBEDTLS_XENON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../mbedtls-xenon" CACHE PATH "Mbed TLS for xsdk")
set(CURL_XENON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../curl-xenon" CACHE PATH "libcurl for xsdk")

if(NOT EXISTS "${MBEDTLS_XENON_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Nao encontrei mbedtls-xenon em ${MBEDTLS_XENON_DIR}")
endif()
if(NOT EXISTS "${CURL_XENON_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Nao encontrei curl-xenon em ${CURL_XENON_DIR}")
endif()

set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory("${MBEDTLS_XENON_DIR}" mbedtls)
set(MBEDTLS_INCLUDE_DIR "${MBEDTLS_XENON_DIR}/include" CACHE PATH "" FORCE)
set(MBEDTLS_LIBRARY mbedtls CACHE STRING "" FORCE)
set(MBEDX509_LIBRARY mbedx509 CACHE STRING "" FORCE)
set(MBEDCRYPTO_LIBRARY mbedcrypto CACHE STRING "" FORCE)
set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${CURL_XENON_DIR}" curl)

file(STRINGS "${SRC}/VERSION" GOLD_VERSION LIMIT_COUNT 1)
if(NOT GOLD_VERSION)
    message(FATAL_ERROR "O arquivo VERSION esta vazio")
endif()

add_custom_command(OUTPUT atlas_data.c
    COMMAND python3 ${SRC}/gerar_atlas.py ${SRC}/atlas.bin atlas_data.c
    DEPENDS ${SRC}/gerar_atlas.py ${SRC}/atlas.bin VERBATIM)
add_executable(default ${SRC}/main.c ${SRC}/app.c ${SRC}/game.c ${SRC}/desenho.c ${SRC}/gfx_xbox.c ${SRC}/som.c ${SRC}/musica.c ${SRC}/rede.c ${SRC}/atualizador.c
    ${CMAKE_CURRENT_BINARY_DIR}/atlas_data.c)
set_target_properties(default PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_include_directories(default PRIVATE ${SRC})
target_compile_definitions(default PRIVATE GOLD_CLICKER_VERSION="${GOLD_VERSION}")
target_link_libraries(default PRIVATE CURL::libcurl mbedtls)
xsdk_add_xex(default TITLE_ID 0x474F4C44 NAME "Gold Clicker" VERSION ${GOLD_VERSION}.0)

# Certificados usados pelo HTTPS do atualizador. Deve ficar ao lado do default.xex.
configure_file("${MBEDTLS_XENON_DIR}/programs/xsdk/cacert.pem" "${CMAKE_CURRENT_BINARY_DIR}/cacert.pem" COPYONLY)
