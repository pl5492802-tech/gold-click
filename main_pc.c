/* Versao de teste no PC: desenha por software e grava telas em PPM. Nao vai para o console. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "app.h"
#include "gfx.h"

static unsigned char *atlas;
static float fb[720][1280][3];

static void carregar(void)
{
    FILE *f = fopen("atlas.bin", "rb");
    unsigned char h[8], r[5];
    assert(f && fread(h, 1, 8, f) == 8 && !memcmp(h, "ATL2", 4));
    atlas = malloc((size_t)ATLAS_W * ATLAS_H * 4);
    size_t i = 0;
    while (i < (size_t)ATLAS_W * ATLAS_H && fread(r, 1, 5, f) == 5)
        for (int n = r[0] + 1; n--; i++) memcpy(atlas + i * 4, r + 1, 4);
    assert(i == (size_t)ATLAS_W * ATLAS_H);
    fclose(f);
}

static int quads;
void gfx_quad(const float p[4][2], float u0, float v0, float u1, float v1, uint32_t c)
{
    quads++;
    float ex = p[1][0] - p[0][0], ey = p[1][1] - p[0][1], fx = p[2][0] - p[0][0], fy = p[2][1] - p[0][1];
    float det = ex * fy - ey * fx;
    if (fabsf(det) < 1e-4f) return;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < 4; i++) {
        x0 = fminf(x0, p[i][0]); x1 = fmaxf(x1, p[i][0]);
        y0 = fminf(y0, p[i][1]); y1 = fmaxf(y1, p[i][1]);
    }
    for (int y = (int)fmaxf(0, y0); y < y1 && y < 720; y++)
        for (int x = (int)fmaxf(0, x0); x < x1 && x < 1280; x++) {
            float dx = x + 0.5f - p[0][0], dy = y + 0.5f - p[0][1];
            float s = (dx * fy - dy * fx) / det, t = (ex * dy - ey * dx) / det;
            if (s < 0 || s >= 1 || t < 0 || t >= 1) continue;
            float u = (u0 + (u1 - u0) * s) * ATLAS_W - 0.5f, v = (v0 + (v1 - v0) * t) * ATLAS_H - 0.5f;
            int iu = (int)floorf(u), iv = (int)floorf(v);
            float du = u - iu, dv = v - iv, k[4] = { 0 };
            for (int q = 0; q < 4; q++) {
                int a = iu + (q & 1), b = iv + (q >> 1);
                if (a < 0 || b < 0 || a >= ATLAS_W || b >= ATLAS_H) continue;
                float w = ((q & 1) ? du : 1 - du) * ((q >> 1) ? dv : 1 - dv);
                for (int n = 0; n < 4; n++) k[n] += atlas[(b * ATLAS_W + a) * 4 + n] * w;
            }
            float al = k[0] / 255 * (c >> 24) / 255.0f;
            for (int n = 0; n < 3; n++) {
                float cor = k[n + 1] * ((c >> (16 - 8 * n)) & 255) / 255.0f;
                fb[y][x][n] = fb[y][x][n] * (1 - al) + cor * al;
            }
        }
}

static void foto(const App *a, const char *nome)
{
    memset(fb, 0, sizeof fb);
    quads = 0;
    app_desenhar(a);
    printf("%s: %d quads\n", nome, quads);
    FILE *f = fopen(nome, "wb");
    fprintf(f, "P6 1280 720 255\n");
    for (int y = 0; y < 720; y++)
        for (int x = 0; x < 1280; x++)
            for (int n = 0; n < 3; n++) fputc((int)fb[y][x][n], f);
    fclose(f);
}

static void quadros(App *a, int n, unsigned seg, unsigned novo)
{
    for (int i = 0; i < n; i++) app_passo(a, seg, i ? 0 : novo, 1.0f / 60);
}

/* um jogador automatico: confere se o equilibrio do jogo anda */
static void equilibrio(void)
{
    Jogo j;
    jogo_novo(&j, 99);
    double marcos[] = { 60, 300, 900, 1800, 3600, 7200 };
    int m = 0;
    for (int t = 0; t <= 7200 * 10; t++) {
        if (t % 2 == 0) jogo_clicar(&j);          /* 5 cliques por segundo */
        jogo_passo(&j, 0.1f);
        if (j.pepita_viva > 0 && j.pepita_viva < 7) jogo_pegar_pepita(&j);
        for (int i = 0; i < NPOD; i++)
            if (!j.pod[i] && j.ouro >= POD[i].custo) jogo_comprar_poder(&j, i);
        int best = -1; double bv = 0;
        for (int i = 0; i < NGER; i++) {
            double v = GER[i].producao / jogo_custo_gerador(&j, i);
            if (v > bv) { bv = v; best = i; }
        }
        if (best >= 0 && j.ouro >= jogo_custo_gerador(&j, best)) jogo_comprar_gerador(&j, best);
        if (m < 6 && t >= marcos[m] * 10) {
            char a[32], b[32]; int maq = 0, pod = 0;
            for (int i = 0; i < NGER; i++) maq += j.ger[i];
            for (int i = 0; i < NPOD; i++) pod += j.pod[i];
            formatar(jogo_por_segundo(&j), a, 32); formatar(j.total_run, b, 32);
            printf("  %4.0f min: %s/s, total %s, %d maquinas, %d poderes, %u barras\n",
                   marcos[m] / 60, a, b, maq, pod, (unsigned)jogo_barras_ganhas(&j));
            m++;
        }
    }
}

static void testes(void)
{
    Jogo a, b;
    jogo_novo(&a, 5);
    a.ouro = 12345.5; a.ger[2] = 7; a.pod[3] = 1; a.barras = 4; a.efeitos = 0;
    uint8_t buf[SAVE_TAM];
    jogo_serializar(&a, buf);
    jogo_novo(&b, 1);
    assert(jogo_carregar(&b, buf, SAVE_TAM));
    assert(b.ouro == a.ouro && b.ger[2] == 7 && b.pod[3] == 1 && b.barras == 4 && !b.efeitos);
    buf[20] ^= 1;
    assert(!jogo_carregar(&b, buf, SAVE_TAM));
    assert(!jogo_carregar(&b, buf, 10));
    jogo_novo(&a, 5);
    assert(!jogo_comprar_gerador(&a, 0) && !jogo_prestigiar(&a));
    a.ouro = 15;
    assert(jogo_comprar_gerador(&a, 0) && a.ger[0] == 1 && a.ouro == 0);
    a.total_run = 4e8;
    assert(jogo_prestigiar(&a) && a.barras == 2 && a.ger[0] == 0);
    /* cofre */
    jogo_novo(&a, 5);
    a.ouro = 1e12;
    assert(!jogo_comprar_macica(&a));
    a.prestigios = 5;
    double antes = jogo_por_clique(&a);
    assert(jogo_comprar_macica(&a) && a.macicas == 1 && a.ouro == 1e12 - 1e9);
    assert(jogo_por_clique(&a) == 2 * antes && jogo_custo_macica(&a) == 1e10);
    a.total_run = 4e8;
    assert(jogo_prestigiar(&a) && a.macicas == 1);
    jogo_serializar(&a, buf);
    jogo_novo(&b, 1);
    assert(jogo_carregar(&b, buf, SAVE_TAM) && b.macicas == 1);
    /* salvamento antigo (versao 1) continua abrindo */
    uint8_t v1[SAVE_TAM_V1];
    memcpy(v1, buf, SAVE_TAM_V1 - 4);
    v1[7] = 1;
    uint32_t h = 2166136261u;
    for (int i = 0; i < SAVE_TAM_V1 - 4; i++) h = (h ^ v1[i]) * 16777619u;
    for (int i = 0; i < 4; i++) v1[SAVE_TAM_V1 - 4 + i] = (uint8_t)(h >> (24 - 8 * i));
    jogo_novo(&b, 1);
    assert(jogo_carregar(&b, v1, SAVE_TAM_V1) && b.macicas == 0 && b.prestigios == a.prestigios);
    puts("testes de regras e salvamento: ok");
}

int main(void)
{
    static App a;
    carregar();
    testes();
    equilibrio();

    app_iniciar(&a, 7);
    for (int i = 0; i < (int)(INTRO_DUR * 60) - 2; i++) {
        app_passo(&a, 0, 0, 1.0f / 60);
        if (i % 4 == 0) { char nome[32]; snprintf(nome, sizeof nome, "pc/a%03d.ppm", i / 4); foto(&a, nome); }
    }
    assert(a.estourou);
    app_iniciar(&a, 7);
    quadros(&a, 40, 0, 0);
    quadros(&a, 2, 0, C_A);
    assert(a.intro_t <= 0 && a.j.cliques == 0);
    quadros(&a, 30, 0, 0);
    foto(&a, "pc/1.ppm");
    a.j.ouro = a.j.total_run = a.j.total_geral = 2.35e6;
    a.j.ger[0] = 30; a.j.ger[1] = 18; a.j.ger[2] = 9; a.j.ger[3] = 4; a.j.ger[4] = 1;
    a.j.pod[0] = a.j.pod[1] = a.j.pod[3] = 1;
    a.sel[0] = 1;
    quadros(&a, 300, 0, 0);
    for (int i = 0; i < 14; i++) quadros(&a, 5, 0, C_A);
    a.j.pepita_viva = 8; a.j.pepita_x = 130; a.j.pepita_y = 330;
    quadros(&a, 2, 0, C_A);
    foto(&a, "pc/2.ppm");
    a.j.pepita_viva = 0;
    quadros(&a, 120, 0, C_RB);
    for (int i = 0; i < 9; i++) quadros(&a, 2, 0, C_BAIXO);
    foto(&a, "pc/3.ppm");
    quadros(&a, 260, 0, C_RB);
    foto(&a, "pc/4.ppm");
    a.j.total_run = 9.2e8;
    quadros(&a, 2, 0, C_RB);
    quadros(&a, 60, C_X, C_X);
    foto(&a, "pc/5.ppm");
    quadros(&a, 2, 0, C_START);
    app_salvo(&a, 1);
    foto(&a, "pc/6.ppm");
    a.pausa = 0;
    a.salvo_t = a.aviso_t = 0;
    a.aba = ABA_COFRE;
    a.j.prestigios = 6; a.j.macicas = 2; a.j.ouro = 3.4e11; a.j.frenesi = 0;
    quadros(&a, 2, 0, 0);
    quadros(&a, 2, 0, C_X);
    assert(a.j.macicas == 3);
    quadros(&a, 200, 0, 0);
    foto(&a, "pc/7.ppm");
    a.j.prestigios = 2; a.j.macicas = 0;
    foto(&a, "pc/8.ppm");

    /* martela botoes ao acaso para achar erros */
    app_iniciar(&a, 3);
    srand(1);
    for (int i = 0; i < 200000; i++) {
        unsigned s = (unsigned)rand() & 4095, n = s & (unsigned)rand() & (unsigned)rand();
        if (i % 5000 == 0) a.j.ouro += 1e9;
        a.pausa = a.pausa && rand() % 20;
        app_passo(&a, s, n, 1.0f / 60);
        if (i % 9973 == 0) app_desenhar(&a);
    }
    puts("200 mil quadros com botoes aleatorios: ok");
    return 0;
}
