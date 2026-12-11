cmake_minimum_required(VERSION 3.25)
project(default C)
set(SRC ${CMAKE_CURRENT_SOURCE_DIR})
# o atlas (artes e fonte) vira um vetor C durante a compilacao
add_custom_command(OUTPUT atlas_data.c
    COMMAND python3 ${SRC}/gerar_atlas.py ${SRC}/atlas.bin atlas_data.c
    DEPENDS ${SRC}/gerar_atlas.py ${SRC}/atlas.bin VERBATIM)
add_executable(default ${SRC}/main.c ${SRC}/app.c ${SRC}/game.c ${SRC}/desenho.c ${SRC}/gfx_xbox.c ${SRC}/som.c ${SRC}/musica.c ${SRC}/rede.c
    ${CMAKE_CURRENT_BINARY_DIR}/atlas_data.c)
set_target_properties(default PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_include_directories(default PRIVATE ${SRC})
xsdk_add_xex(default TITLE_ID 0x474F4C44 NAME "Gold Clicker")
