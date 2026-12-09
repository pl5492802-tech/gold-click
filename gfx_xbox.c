/* GPU do console: o atlas vai para a memoria de video e cada gfx_quad e um retangulo texturizado. */
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "gfx_xbox.h"
#include "sprite_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/log.h"
#include "xsdk/shader.h"
#include "xsdk/texture.h"

extern const uint8_t atlas_data[];
extern const uint32_t atlas_size;

enum { CANTOS = 6, FLOATS = 4, PASSO = FLOATS * 4, SPRITE_BYTES = CANTOS * PASSO,
       BLOCOS = 4, POR_BLOCO = 1024, FAIXA = 32 };

static XsdkTexture atlas;
static XsdkSamplerState amostra;
static XsdkShader vs, ps;
static XsdkBlendState mistura;
static XsdkDepthStencilState profundidade;
static XsdkRasterState raster;
static volatile uint32_t *anel;
static uint32_t bloco, usados, cercas[BLOCOS];
static float ox, oy, tela_w, tela_h;

static const XsdkVertexElement formato[] = {
    { .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 0 },
    { .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 8 },
};

/* atlas.bin: "ATL2", largura, altura, blocos (repeticoes-1, A, R, G, B) */
static int carregar_atlas(void)
{
    const uint8_t *p = atlas_data + 8, *fim = atlas_data + atlas_size;
    if (!NT_SUCCESS(xsdk_texture_create(&atlas, XSDK_FORMAT_A8R8G8B8, ATLAS_W, ATLAS_H, 1, true)))
        return 0;
    uint32_t *faixa = malloc(ATLAS_W * FAIXA * 4);
    if (!faixa) return 0;
    uint32_t sobra = 0, cor = 0;
    for (int y = 0; y < ATLAS_H; y += FAIXA) {
        for (int i = 0; i < ATLAS_W * FAIXA; i++) {
            if (!sobra) {
                if (p + 5 > fim) { free(faixa); return 0; }
                sobra = p[0] + 1u;
                cor = (uint32_t)p[1] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 8 | p[4];
                p += 5;
            }
            faixa[i] = cor;
            sobra--;
        }
        xsdk_texture_upload_rows(&atlas, 0, y, FAIXA, faixa, ATLAS_W * 4);
    }
    free(faixa);
    xsdk_gpu_invalidate(atlas.address, atlas.size_bytes);
    return 1;
}

int gfx_abrir(void)
{
    if (!carregar_atlas()) return 0;
    const XsdkSampler s = { .mag_filter = XSDK_FILTER_LINEAR, .min_filter = XSDK_FILTER_LINEAR,
        .mip_filter = XSDK_FILTER_POINT, .address_u = XSDK_ADDRESS_CLAMP,
        .address_v = XSDK_ADDRESS_CLAMP, .address_w = XSDK_ADDRESS_CLAMP };
    xsdk_texture_sampler_state(&amostra, &s);
    if (!NT_SUCCESS(xsdk_shader_load(&vs, sprite_vert.container, sprite_vert.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_load(&ps, sprite_frag.container, sprite_frag.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_set_vertex_layout(&vs, formato, 2, (const uint32_t[]){ PASSO })))
        return 0;
    anel = xsdk_gpu_alloc(BLOCOS * POR_BLOCO * SPRITE_BYTES);
    if (!anel) return 0;
    const XsdkBlend b = { .color_source = XSDK_BLEND_SRC_ALPHA, .color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
        .color_op = XSDK_BLEND_OP_ADD, .alpha_source = XSDK_BLEND_ONE,
        .alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA, .alpha_op = XSDK_BLEND_OP_ADD,
        .write_mask = XSDK_WRITE_ALL };
    xsdk_gpu_blend_state(&mistura, &b);
    xsdk_gpu_depth_stencil_state(&profundidade, &(const XsdkDepthStencil){ .depth_test = false });
    xsdk_gpu_raster_state(&raster, &(const XsdkRaster){ .cull = XSDK_CULL_NONE });
    return 1;
}

/* o campo de 1280x720 fica centrado na tela */
void gfx_quadro(uint32_t largura, uint32_t altura)
{
    tela_w = (float)largura;
    tela_h = (float)altura;
    ox = (float)(((int)largura - 1280) / 2);
    oy = (float)(((int)altura - 720) / 2);
}

void gfx_quad(const float p[4][2], float u0, float v0, float u1, float v1, uint32_t argb)
{
    if (!(argb >> 24)) return;
    if (usados == POR_BLOCO) {
        /* so reescreve um bloco depois que a GPU passou por ele */
        cercas[bloco] = xsdk_gpu_fence();
        bloco = (bloco + 1) % BLOCOS;
        usados = 0;
        if (cercas[bloco] && !NT_SUCCESS(xsdk_gpu_wait(cercas[bloco], 1000)))
            xsdk_log_write("gold: a GPU demorou");
    }
    const float dx = ox - 0.5f, dy = oy - 0.5f;
    const float q[CANTOS][FLOATS] = {
        { p[0][0] + dx, p[0][1] + dy, u0, v0 }, { p[1][0] + dx, p[1][1] + dy, u1, v0 },
        { p[2][0] + dx, p[2][1] + dy, u0, v1 }, { p[2][0] + dx, p[2][1] + dy, u0, v1 },
        { p[1][0] + dx, p[1][1] + dy, u1, v0 }, { p[3][0] + dx, p[3][1] + dy, u1, v1 } };
    uint32_t palavras[CANTOS * FLOATS];
    memcpy(palavras, q, sizeof q);
    volatile uint32_t *dst = anel + (bloco * POR_BLOCO + usados) * (SPRITE_BYTES / 4);
    for (int i = 0; i < CANTOS * FLOATS; i++) dst[i] = palavras[i];
    usados++;

    const float clip[4] = { 2.0f / tela_w, -2.0f / tela_h, -1.0f, 1.0f };
    const float cor[4] = { (argb >> 16 & 255) / 255.0f, (argb >> 8 & 255) / 255.0f,
                           (argb & 255) / 255.0f, (argb >> 24) / 255.0f };
    xsdk_gpu_set_shaders(&vs, &ps);
    xsdk_built_shader_set_literals(&sprite_vert);
    xsdk_built_shader_set_literals(&sprite_frag);
    xsdk_gpu_set_vertex_constants(SPRITE_VERT_PUSH, clip, SPRITE_VERT_PUSH_REGISTERS);
    xsdk_gpu_set_pixel_constants(SPRITE_FRAG_PUSH, cor, SPRITE_FRAG_PUSH_REGISTERS);
    xsdk_gpu_set_texture(SPRITE_FRAG_SAMPLER_0_0, &atlas, &amostra);
    xsdk_gpu_set_blend(&mistura);
    xsdk_gpu_set_depth_stencil(&profundidade);
    xsdk_gpu_set_raster(&raster);
    uint32_t endereco = xsdk_gpu_address(dst);
    xsdk_gpu_invalidate(endereco, SPRITE_BYTES);
    xsdk_gpu_set_vertices(0, endereco, SPRITE_BYTES);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, CANTOS);
}
