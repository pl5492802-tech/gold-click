#include <math.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "atualizador.h"
#include "atualizador_config.h"

#define MX 300.0f          /* centro da moeda */
#define MY 405.0f
#define VISIVEIS 7
#define OURO_TXT 0xFFFFD23C
#define CINZA 0xFFA9A3B5

static const struct { const char *nome; uint32_t cor; const char *nome_es; } MOEDAS[NMACICA + 1] = {
    { "Ouro", 0xFFFFFFFF, "Oro" }, { "Rubi", 0xFFFF5468, "Rubí" }, { "Esmeralda", 0xFF4CE884, "Esmeralda" },
    { "Safira", 0xFF529CFF, "Zafiro" }, { "Ametista", 0xFFC274FF, "Amatista" }, { "Diamante", 0xFFC4F8FF, "Diamante" },
    { "Platina", 0xFFEEEAFF, "Platino" }, { "Fogo", 0xFFFF7418, "Fuego" }, { "Obsidiana", 0xFF7A70A0, "Obsidiana" },
    { "Solar", 0xFFFFF070, "Solar" }, { "Cósmica", 0xFFFF80E0, "Cósmica" },
};

/* desenha a moeda do nivel n; a Cosmica muda de cor sozinha */
static void moeda(int n, float t, float x, float y, float lado, float al)
{
    uint32_t cor = MOEDAS[n].cor;
    if (n == NMACICA) {
        uint32_t r = (uint32_t)(180 + 75 * sinf(t * 1.7f)), g = (uint32_t)(180 + 75 * sinf(t * 1.7f + 2.1f));
        uint32_t b = (uint32_t)(180 + 75 * sinf(t * 1.7f + 4.2f));
        cor = 0xFF000000 | r << 16 | g << 8 | b;
    }
    if (al < 0) al = 0;
    if (al > 1) al = 1;
    cor = (cor & 0xFFFFFF) | (uint32_t)(255 * al) << 24;
    spr(n ? S_MOEDA_CLARA : S_MOEDA, x, y, lado, lado, cor);
    if (n)      /* reflexo branco, para a moeda colorida parecer metal ou pedra */
        spr(S_BRILHO, x + lado * 0.08f, y + lado * 0.04f, lado * 0.55f, lado * 0.55f,
            0x00FFFFFF | (uint32_t)(150 * al) << 24);
}

#define CRISTAL_TXT 0xFF7CF0FF

/* triangulo liso (usa o pixel branco do atlas) */
static void tri(float ax, float ay, float bx, float by, float cx, float cy, uint32_t cor)
{
    const float p[4][2] = { { ax, ay }, { bx, by }, { cx, cy }, { cx, cy } };
    const Sprite *b = &SPR[S_BRANCO];
    gfx_quad(p, (b->x + 3.0f) / ATLAS_W, (b->y + 3.0f) / ATLAS_H,
             (b->x + 5.0f) / ATLAS_W, (b->y + 5.0f) / ATLAS_H, cor);
}

static uint32_t tom(uint32_t rgb, float k, float al)
{
    uint32_t r = (uint32_t)(((rgb >> 16) & 255) * k), g = (uint32_t)(((rgb >> 8) & 255) * k), b = (uint32_t)((rgb & 255) * k);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    if (al < 0) al = 0;
    if (al > 1) al = 1;
    return (uint32_t)(255 * al) << 24 | r << 16 | g << 8 | b;
}

/* cristal lapidado desenhado com triangulos; (x, y) = canto de cima, como a moeda */
/* cristal do mundo 2: aglomerado de quartzo (tres pontas hexagonais) */
static void gema(float t, float x, float y, float lado, float al)
{
    static const struct { float p[6]; uint32_t c; } Q[] = {
        { { -0.607f, 0.802f, -0.424f, 0.782f, -0.782f, 0.209f }, 0x3A2C5A },
        { { -0.607f, 0.802f, -0.782f, 0.209f, -0.965f, 0.229f }, 0x3A2C5A },
        { { -0.424f, 0.782f, -0.251f, 0.674f, -0.609f, 0.101f }, 0x3A2C5A },
        { { -0.424f, 0.782f, -0.609f, 0.101f, -0.782f, 0.209f }, 0x3A2C5A },
        { { -0.251f, 0.674f, -0.175f, 0.532f, -0.532f, -0.041f }, 0x3A2C5A },
        { { -0.251f, 0.674f, -0.532f, -0.041f, -0.609f, 0.101f }, 0x3A2C5A },
        { { -0.965f, 0.229f, -0.782f, 0.209f, -0.951f, -0.230f }, 0x3A2C5A },
        { { -0.782f, 0.209f, -0.609f, 0.101f, -0.951f, -0.230f }, 0x3A2C5A },
        { { -0.609f, 0.101f, -0.532f, -0.041f, -0.951f, -0.230f }, 0x3A2C5A },
        { { -0.590f, 0.726f, -0.437f, 0.725f, -0.766f, 0.199f }, 0xC6BFDC },
        { { -0.590f, 0.726f, -0.766f, 0.199f, -0.918f, 0.200f }, 0xC6BFDC },
        { { -0.437f, 0.725f, -0.301f, 0.640f, -0.630f, 0.114f }, 0xF8EFFF },
        { { -0.437f, 0.725f, -0.630f, 0.114f, -0.766f, 0.199f }, 0xF8EFFF },
        { { -0.301f, 0.640f, -0.250f, 0.514f, -0.579f, -0.012f }, 0x928DA3 },
        { { -0.301f, 0.640f, -0.579f, -0.012f, -0.630f, 0.114f }, 0x928DA3 },
        { { -0.918f, 0.200f, -0.766f, 0.199f, -0.908f, -0.160f }, 0xE2DAFC },
        { { -0.766f, 0.199f, -0.630f, 0.114f, -0.908f, -0.160f }, 0xFFFFFF },
        { { -0.630f, 0.114f, -0.579f, -0.012f, -0.908f, -0.160f }, 0xB1AAC4 },
        { { 0.206f, 0.529f, 0.293f, 0.684f, 0.632f, 0.182f }, 0x3A2C5A },
        { { 0.206f, 0.529f, 0.632f, 0.182f, 0.544f, 0.027f }, 0x3A2C5A },
        { { 0.293f, 0.684f, 0.456f, 0.794f, 0.794f, 0.292f }, 0x3A2C5A },
        { { 0.293f, 0.684f, 0.794f, 0.292f, 0.632f, 0.182f }, 0x3A2C5A },
        { { 0.456f, 0.794f, 0.612f, 0.803f, 0.951f, 0.301f }, 0x3A2C5A },
        { { 0.456f, 0.794f, 0.951f, 0.301f, 0.794f, 0.292f }, 0x3A2C5A },
        { { 0.544f, 0.027f, 0.632f, 0.182f, 0.950f, -0.136f }, 0x3A2C5A },
        { { 0.632f, 0.182f, 0.794f, 0.292f, 0.950f, -0.136f }, 0x3A2C5A },
        { { 0.794f, 0.292f, 0.951f, 0.301f, 0.950f, -0.136f }, 0x3A2C5A },
        { { 0.282f, 0.514f, 0.340f, 0.649f, 0.648f, 0.193f }, 0xC6BFDC },
        { { 0.282f, 0.514f, 0.648f, 0.193f, 0.590f, 0.058f }, 0xC6BFDC },
        { { 0.340f, 0.649f, 0.466f, 0.734f, 0.774f, 0.278f }, 0xF8EFFF },
        { { 0.340f, 0.649f, 0.774f, 0.278f, 0.648f, 0.193f }, 0xF8EFFF },
        { { 0.466f, 0.734f, 0.598f, 0.726f, 0.905f, 0.270f }, 0x928DA3 },
        { { 0.466f, 0.734f, 0.905f, 0.270f, 0.774f, 0.278f }, 0x928DA3 },
        { { 0.590f, 0.058f, 0.648f, 0.193f, 0.904f, -0.068f }, 0xE2DAFC },
        { { 0.648f, 0.193f, 0.774f, 0.278f, 0.904f, -0.068f }, 0xFFFFFF },
        { { 0.774f, 0.278f, 0.905f, 0.270f, 0.904f, -0.068f }, 0xB1AAC4 },
        { { -0.335f, 0.715f, -0.104f, 0.795f, -0.104f, -0.240f }, 0x3A2C5A },
        { { -0.335f, 0.715f, -0.104f, -0.240f, -0.335f, -0.320f }, 0x3A2C5A },
        { { -0.104f, 0.795f, 0.180f, 0.795f, 0.180f, -0.240f }, 0x3A2C5A },
        { { -0.104f, 0.795f, 0.180f, -0.240f, -0.104f, -0.240f }, 0x3A2C5A },
        { { 0.180f, 0.795f, 0.375f, 0.715f, 0.375f, -0.320f }, 0x3A2C5A },
        { { 0.180f, 0.795f, 0.375f, -0.320f, 0.180f, -0.240f }, 0x3A2C5A },
        { { -0.335f, -0.320f, -0.104f, -0.240f, 0.020f, -0.852f }, 0x3A2C5A },
        { { -0.104f, -0.240f, 0.180f, -0.240f, 0.020f, -0.852f }, 0x3A2C5A },
        { { 0.180f, -0.240f, 0.375f, -0.320f, 0.020f, -0.852f }, 0x3A2C5A },
        { { -0.280f, 0.660f, -0.085f, 0.740f, -0.085f, -0.240f }, 0xC6BFDC },
        { { -0.280f, 0.660f, -0.085f, -0.240f, -0.280f, -0.320f }, 0xC6BFDC },
        { { -0.085f, 0.740f, 0.155f, 0.740f, 0.155f, -0.240f }, 0xF8EFFF },
        { { -0.085f, 0.740f, 0.155f, -0.240f, -0.085f, -0.240f }, 0xF8EFFF },
        { { 0.155f, 0.740f, 0.320f, 0.660f, 0.320f, -0.320f }, 0x928DA3 },
        { { 0.155f, 0.740f, 0.320f, -0.320f, 0.155f, -0.240f }, 0x928DA3 },
        { { -0.280f, -0.320f, -0.085f, -0.240f, 0.020f, -0.770f }, 0xE2DAFC },
        { { -0.085f, -0.240f, 0.155f, -0.240f, 0.020f, -0.770f }, 0xFFFFFF },
        { { 0.155f, -0.240f, 0.320f, -0.320f, 0.020f, -0.770f }, 0xB1AAC4 }
    };
    float s = lado / 2, cx = x + s, cy = y + s;
    for (int i = 0; i < (int)(sizeof Q / sizeof Q[0]); i++) {
        const float *p = Q[i].p;
        tri(cx + p[0] * s * 0.9f, cy + p[1] * s * 0.9f, cx + p[2] * s * 0.9f, cy + p[3] * s * 0.9f,
            cx + p[4] * s * 0.9f, cy + p[5] * s * 0.9f, tom(Q[i].c, 1, al));
    }
    float b = 0.5f + 0.5f * sinf(t * 2.3f);         /* brilho que pisca */
    spr(S_BRILHO, cx - 0.4f * s, cy - 0.75f * s, 0.6f * s, 0.6f * s, 0x00FFFFFF | (uint32_t)(200 * al * b) << 24);
}

#define LAVA_TXT 0xFFFF8A3C
#define CORAL_TXT 0xFF55D9E8
#define ASTRO_TXT 0xFFC7A7FF

static void risco(float x0, float y0, float x1, float y1, float esp, uint32_t cor);

/* rocha de magma: pedra de basalto facetada (luz de cima e da esquerda), rachaduras de lava
   brilhando, miolo incandescente e brasas subindo */
static void rocha(float t, float x, float y, float lado, float al)
{
    enum { N = 12 };
    static const float r[N] = { 0.94f, 0.82f, 0.97f, 0.86f, 0.93f, 0.80f, 0.96f, 0.85f, 0.99f, 0.83f, 0.95f, 0.88f };
    static const float rel[N] = { 1.00f, 0.82f, 1.10f, 0.90f, 0.78f, 1.05f, 0.88f, 1.12f, 0.80f, 0.95f, 1.08f, 0.85f };
    float s = lado / 2, cx = x + s, cy = y + s, pulso = 0.75f + 0.25f * sinf(t * 3.1f);
    float vx[N], vy[N], wx[N], wy[N], ox[N], oy[N];
    for (int i = 0; i < N; i++) {
        float a = i * 6.2832f / N + 0.2f;
        vx[i] = cx + cosf(a) * r[i] * s;  vy[i] = cy + sinf(a) * r[i] * s * 0.96f;
        wx[i] = cx + cosf(a + 0.12f) * r[i] * s * 0.56f;  wy[i] = cy + sinf(a + 0.12f) * r[i] * s * 0.56f;
        ox[i] = cx + cosf(a) * r[i] * s * 1.07f;  oy[i] = cy + sinf(a) * r[i] * s * 1.07f * 0.96f;
    }
    spr(S_BRILHO, x - lado * 0.14f, y - lado * 0.14f, lado * 1.28f, lado * 1.28f, 0x00FF5010 | (uint32_t)(110 * al * pulso) << 24);
    for (int i = 0; i < N; i++) {                               /* contorno escuro */
        int j = (i + 1) % N;
        tri(cx, cy, ox[i], oy[i], ox[j], oy[j], tom(0x120808, 1, al));
    }
    for (int i = 0; i < N; i++) {                               /* facetas: duas fileiras */
        int j = (i + 1) % N;
        float am = (i + 0.5f) * 6.2832f / N + 0.2f;
        float luz = 0.5f + 0.5f * cosf(am + 2.356f);            /* luz vem de cima e da esquerda */
        float ka = 0.45f + 0.85f * luz * rel[i], kb = 0.30f + 0.70f * luz * rel[j];
        tri(vx[i], vy[i], vx[j], vy[j], wx[j], wy[j], tom(0x5A4A4E, ka, al));
        tri(vx[i], vy[i], wx[j], wy[j], wx[i], wy[i], tom(0x44363A, kb, al));
    }
    for (int i = 0; i < N; i++) {                               /* aresta clara nas faces viradas para a luz */
        int j = (i + 1) % N;
        float am = (i + 0.5f) * 6.2832f / N + 0.2f;
        if (cosf(am + 2.356f) > 0.55f) risco(vx[i], vy[i], vx[j], vy[j], s * 0.035f, tom(0xA89096, 1, al));
    }
    for (int k = 0; k < 5; k++) {                               /* rachaduras de lava */
        float a = k * 1.2566f + 0.35f, c = cosf(a), sn = sinf(a), p = -sn, q = c;
        float d[4] = { 0.16f, 0.42f, 0.68f, 0.93f }, off[4] = { 0, 0.10f, -0.09f, 0.06f };
        float px[4], py[4];
        for (int i = 0; i < 4; i++) { px[i] = cx + (c * d[i] + p * off[i]) * s; py[i] = cy + (sn * d[i] + q * off[i]) * s; }
        for (int i = 0; i < 3; i++) {
            risco(px[i], py[i], px[i + 1], py[i + 1], s * 0.12f * (1 - i * 0.2f), tom(0xFF4010, 1, al * 0.45f * pulso));
            risco(px[i], py[i], px[i + 1], py[i + 1], s * 0.045f * (1 - i * 0.15f), tom(0xFFC850, pulso + 0.25f, al));
        }
    }
    spr(S_BOLA, cx - s * 0.36f, cy - s * 0.36f, s * 0.72f, s * 0.72f, tom(0xE03A08, pulso, al));   /* miolo incandescente */
    spr(S_BOLA, cx - s * 0.26f, cy - s * 0.26f, s * 0.52f, s * 0.52f, tom(0xFF8A18, pulso + 0.1f, al));
    spr(S_BOLA, cx - s * 0.15f, cy - s * 0.15f, s * 0.30f, s * 0.30f, tom(0xFFD860, pulso + 0.2f, al));
    spr(S_BOLA, cx - s * 0.07f, cy - s * 0.07f, s * 0.14f, s * 0.14f, tom(0xFFFBD0, 1, al));
    spr(S_BRILHO, cx - s * 0.7f, cy - s * 0.7f, s * 1.4f, s * 1.4f, 0x00FF8020 | (uint32_t)(150 * al * pulso) << 24);
    for (int i = 0; i < 6; i++) {                               /* brasas subindo */
        float ph = fmodf(t * 0.45f + i * 0.17f, 1.0f);
        float ex = cx + (sinf(i * 2.3f + t * 1.1f) * 0.55f) * s, ey = cy - s * (0.15f + 1.0f * ph);
        float e = lado * (0.035f - 0.015f * ph);
        spr(S_BOLA, ex - e, ey - e, e * 2, e * 2, tom(0xFFB040, 1, al * (1 - ph)));
    }
}

static uint32_t alfa(uint32_t c, float a);

/* Clicador de coral: ramos arredondados com pontas em rosa, ciano e lilas. */
static void coral_icone(float t, float x, float y, float lado, float al)
{
    /* Arte enviada: coral completo usado como clicador do Mundo Aquatico. */
    float pulso = 1.0f + 0.018f * sinf(t * 3.0f);
    float w = lado * pulso, h = w * 410.0f / 512.0f;   /* mantem a proporcao 512x410 do sprite */
    spr(S_CORAL, x + (lado-w)*0.5f, y + (lado-h)*0.5f, w, h, alfa(0xFFFFFFFF, al));
}

/* Estrela de cinco pontas para o Mundo Celestial. */
static void estrela_icone(float t, float x, float y, float lado, float al)
{
    float cx=x+lado*0.5f,cy=y+lado*0.5f,ro=lado*0.47f,ri=lado*0.205f;
    float px[10],py[10];
    for(int i=0;i<10;i++){float a=-1.5707963f+i*0.6283185f;float r=(i&1)?ri:ro;px[i]=cx+cosf(a)*r;py[i]=cy+sinf(a)*r;}
    spr(S_BRILHO,cx-lado*0.65f,cy-lado*0.65f,lado*1.3f,lado*1.3f,alfa(0xFFB58CFF,0.42f+0.25f*sinf(t*3.0f)));
    for(int i=0;i<10;i++){int k=(i+1)%10;tri(cx,cy,px[i],py[i],px[k],py[k],tom((i&1)?0xFF7E5BEA:0xFFFFE8A0,1.0f,al));}
    risco(px[0],py[0],px[2],py[2],lado*0.025f,tom(0xFFFFFFFF,1,al));
}

/* alga: tres folhas onduladas */
static void alga_icone(float t, float x, float y, float lado, float al)
{
    for (int f = -1; f <= 1; f++) {
        float px = x + lado * 0.5f, py = y + lado * 0.95f;
        for (int i = 1; i <= 4; i++) {
            float nx = x + lado * (0.5f + f * 0.09f * i + 0.08f * sinf(t * 3 + i * 1.6f + f));
            float ny = y + lado * (0.95f - (f ? 0.18f : 0.22f) * i);
            risco(px, py, nx, ny, lado * (0.17f - 0.025f * i), alfa(f ? 0xFF2FA866 : 0xFF5CE68A, al));
            px = nx; py = ny;
        }
    }
}

/* pepita de cada mundo: ouro, cristal, magma, alga ou estrela */
static void pepita_mundo(int mundo, float t, float x, float y, float lado, float al)
{
    if (al > 1) al = 1;
    if (mundo == 1) gema(t, x, y, lado, al);
    else if (mundo == 2) rocha(t, x, y, lado, al);
    else if (mundo == 3) alga_icone(t, x, y, lado, al);
    else if (mundo == 4) estrela_icone(t, x, y, lado, al);
    else spr(S_PEPITA, x, y, lado, lado, alfa(0xFFFFFFFF, al));
}

/* moeda no mundo do ouro, cristal no mundo de cristal, rocha no de lava */
static void icone_mundo(const Jogo *j, float t, float x, float y, float lado, float al);

static void icone_mundo(const Jogo *j, float t, float x, float y, float lado, float al)
{
    if (j->mundo == 4) {
        /* o pau fica parado; so a helice (com o miolo) gira, em torno do miolo (64,48 na arte 128x132) */
        float k = lado / 128.0f;
        spr(S_MAPA_CATAVENTO_PAU, x, y, lado, 132.0f * k, alfa(0xFFFFFFFF, al));
        spr_rot(S_MAPA_CATAVENTO_HELICE, x + 64.0f * k, y + 48.0f * k, 100.0f * k, t * 1.35f, alfa(0xFFFFFFFF, al));
    }
    else if (j->mundo == 3) coral_icone(t,x,y,lado,al);
    else if (j->mundo == 2 && lado < 60) {
        spr(S_BOLA, x, y, lado, lado, tom(0xC03010, 1, al));
        spr(S_BOLA, x + lado * 0.25f, y + lado * 0.25f, lado * 0.5f, lado * 0.5f, tom(0xFFC040, 1, al));
    } else if (j->mundo == 2) rocha(t, x, y, lado, al);
    else if (j->mundo == 1) gema(t, x, y, lado, al);
    else moeda(j->macicas, t, x, y, lado, al);
}

static float acaso(App *a)          /* 0..1, so para efeitos */
{
    uint32_t x = a->sorte ? a->sorte : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    a->sorte = x;
    return (float)(x >> 8) / 16777216.0f;
}

void app_iniciar(App *a, uint32_t semente)
{
    memset(a, 0, sizeof *a);
    a->slot_ativo = -1;
    jogo_novo(&a->j, semente);
    a->intro_t = INTRO_DUR;
    a->intro_prox = 0.6f;
}

static void flutuar(App *a, float x, float y, const char *s, int crit)
{
    Flut *f = &a->flut[a->iflut++ % NFLUT];
    f->x = x; f->y = y; f->vida = 1; f->crit = crit;
    snprintf(f->s, sizeof f->s, "%s", s);
}

static void espalhar(App *a, float x, float y, int n, int tipo)
{
    for (int i = 0; i < n; i++) {
        Part *p = &a->part[a->ipart++ % NPART];
        float ang = acaso(a) * 6.2832f, v = 120 + acaso(a) * 300;
        p->x = x; p->y = y;
        p->vx = cosf(ang) * v;
        p->vy = sinf(ang) * v - 220;
        p->vida = 0.6f + acaso(a) * 0.5f;
        p->tam = 14 + acaso(a) * 20;
        p->tipo = tipo;
    }
}

static void avisar(App *a, const char *t, const char *t2)
{
    snprintf(a->aviso, sizeof a->aviso, "%s", t);
    snprintf(a->aviso2, sizeof a->aviso2, "%s", t2);
    a->aviso_t = 3.5f;
}

void app_salvo(App *a, int ok)
{
    a->salvo_ok = ok;
    a->salvo_t = ok ? 2.5f : 6.0f;
}

void app_voltou(App *a, const Retorno *r)
{
    a->ret = *r;
    a->volta = 1;
}

void app_carregado(App *a)
{
    avisar(a, TR("JOGO CARREGADO", "PARTIDA CARGADA"), TR("Continuando de onde você parou", "Continuando desde donde lo dejaste"));
}

void app_slot_info(App *a, int slot, const Jogo *j, int existe)
{
    if (slot < 0 || slot >= 3) return;
    a->save_existe[slot] = (uint8_t)!!existe;
    if (existe && j) a->saves[slot] = *j;
    else jogo_novo(&a->saves[slot], (uint32_t)(slot + 1) * 0x12345u);
}

void app_slot_ativar(App *a, int slot, const Jogo *j, int existe)
{
    if (slot < 0 || slot >= 3) return;
    a->slot_ativo = slot;
    if (existe && j) {
        a->j = *j;
        app_carregado(a);
    } else {
        jogo_novo(&a->j, (uint32_t)(slot + 1) * 0x12345u);
        a->j.mundo = 0;
        avisar(a, TR("NOVO SAVE", "NUEVA PARTIDA"), TR("Sua jornada começa no Mundo da Moeda", "Tu aventura comienza en el Mundo de la Moneda"));
    }
    if (a->rank_visto) { a->j.rank_vezes++; a->rank_visto = 0; }
    app_slot_info(a, slot, &a->j, 1);
    a->tela_saves = 0;
    a->lobby = 0;
    a->mapa = 0;
    a->gravar = 1;
}

static void clicar(App *a)
{
    char n[24], s[32];
    unsigned antes = a->j.eventos;
    a->j.eventos &= ~(unsigned)EV_CRITICO;
    jogo_clicar(&a->j);
    int crit = !!(a->j.eventos & EV_CRITICO);
    a->j.eventos |= antes;
    formatar(a->j.ultimo_ganho, n, sizeof n);
    snprintf(s, sizeof s, "+%s", n);
    flutuar(a, MX - 130 + acaso(a) * 260, MY - 150 + acaso(a) * 90, s, crit);
    espalhar(a, MX - 60 + acaso(a) * 120, MY - 40 + acaso(a) * 80, crit ? 14 : 3, 0);
    a->aperto = 1;
    if (crit) a->tremor = 1;
}

static const int QTD_N[4] = { 1, 10, 100, 0 };     /* 0 = o maximo que der */

static void qtd_nome(int q, char *s, int n)
{
    if (q == 3) snprintf(s, n, "%s", TR("MÁX", "MÁX"));
    else snprintf(s, n, "x%d", QTD_N[q]);
}

/* nome curto de cada tipo de missao diaria */
static const char *missao_nome(int tipo)
{
    switch (tipo) {
    case M_CLIQUES:  return TR("Clicar na moeda", "Hacer clic en la moneda");
    case M_PEPITAS:  return TR("Pegar pepitas", "Atrapar pepitas");
    case M_CRITICOS: return TR("Acertar cliques críticos", "Lograr clics críticos");
    case M_MAQUINAS: return TR("Comprar máquinas", "Comprar máquinas");
    default:         return TR("Jogar por 10 minutos", "Jugar 10 minutos");
    }
}

static int mundo_atual;   /* copia de a->j.mundo para linhas() */

static int linhas(int aba)
{
    return aba == ABA_GARIMPO ? NGER : aba == ABA_PODERES ? NPODX + (mundo_atual == 2 ? NPODL : (mundo_atual == 3 || mundo_atual == 4) ? NPODC : mundo_atual ? NPODC : NPOD) : aba == ABA_CONQUISTAS ? NCONQ : aba == ABA_OFFLINE || aba == ABA_MISSOES ? 2 : 1;
}

static void mover(App *a, int d)
{
    mundo_atual = a->j.mundo;
    int n = linhas(a->aba), *s = &a->sel[a->aba], *r = &a->rolagem[a->aba];
    if (*s >= n) *s = 0;
    if (*r > *s) *r = *s;
    *s = (*s + d + n) % n;
    if (*s < *r) *r = *s;
    if (*s >= *r + VISIVEIS) *r = *s - VISIVEIS + 1;
}

/* abre a tela do ranking (do lobby ou do menu de pausa) e pede os dados */
static void conq_recompensa(const Conquista *c, char *s, int n);

static void abrir_ranking(App *a)
{
    if (a->slot_ativo >= 0) a->j.rank_vezes++;   /* conquista Competidor */
    else a->rank_visto = 1;
    double m[5] = { 0 };
    for (int i = 0; i < 3; i++) {
        const Jogo *j = a->slot_ativo == i ? &a->j : &a->saves[i];
        if (!a->save_existe[i] && a->slot_ativo != i) continue;
        const double t[5] = { j->total_geral, j->cristal_total, j->magma_total, j->corais_total, j->astros_total };
        for (int w = 0; w < 5; w++) if (t[w] > m[w]) m[w] = t[w];
    }
    if (!a->lobby) {                     /* jogando: vale o que esta na tela agora */
        const double t[5] = { a->j.total_geral, a->j.cristal_total, a->j.magma_total, a->j.corais_total, a->j.astros_total };
        for (int w = 0; w < 5; w++) if (t[w] > m[w]) m[w] = t[w];
    }
    memcpy(a->rank_todos, m, sizeof m);
    a->rank_pontos = m[a->rank_mundo];
    a->ranking = 1; a->rank_pedir = 1; a->rank_estado = RANK_CARREGANDO;
    a->eventos |= EV_CLIQUE;
}

/* controles do ranking: B/BACK fecha (e volta para a pausa se veio de la); Y, LB e RB trocam de mundo */
static void ranking_passo(App *a, unsigned novo)
{
    if (novo & (C_B | C_BACK)) {
        a->ranking = 0;
        if (a->rank_da_pausa) { a->rank_da_pausa = 0; a->pausa = 1; }
    } else if ((novo & (C_Y | C_LB | C_RB)) && a->rank_estado != RANK_CARREGANDO) {
        if (novo & C_LB) a->rank_mundo = (a->rank_mundo + 4) % 5;
        if (novo & C_RB) a->rank_mundo = (a->rank_mundo + 1) % 5;
        a->rank_pontos = a->rank_todos[a->rank_mundo];
        a->rank_n = 0;
        a->rank_pedir = 1; a->rank_estado = RANK_CARREGANDO;
    }
}

static void pausa(App *a, unsigned novo)
{
    if (novo & (C_START | C_B)) { a->pausa = 0; a->gravar = 1; return; }
    if (novo & C_CIMA) a->pausa_sel = (a->pausa_sel + 8) % 9;
    if (novo & C_BAIXO) a->pausa_sel = (a->pausa_sel + 1) % 9;
    if (!(novo & C_A)) return;
    if (a->pausa_sel == 0) a->pausa = 0;
    else if (a->pausa_sel == 1) { }               /* salvar agora: so o pedido abaixo */
    else if (a->pausa_sel == 2) a->j.efeitos ^= 1;
    else if (a->pausa_sel == 3) a->j.musica ^= 1;
    else if (a->pausa_sel == 4) a->j.vibracao ^= 1;
    else if (a->pausa_sel == 5) { a->pausa = 0; a->mapa = 1; a->mapa_sel = a->j.mundo; }
    else if (a->pausa_sel == 6) { a->pausa = 0; a->rank_da_pausa = 1; abrir_ranking(a); }
    else if (a->pausa_sel == 7) { a->j.idioma ^= 1; g_idioma = a->j.idioma; }
    else {                                        /* Salvar e voltar ao lobby (sair do jogo e so no botao Sair do lobby) */
        a->pausa = 0;
        a->mapa = a->ranking = a->rank_da_pausa = 0;
        a->lobby = 1; a->lobby_sel = 0; a->lobby_fase = 0;
        memset(a->part, 0, sizeof a->part);
        memset(a->flut, 0, sizeof a->flut);
        a->aperto = a->tremor = 0;
        if (a->slot_ativo >= 0) app_slot_info(a, a->slot_ativo, &a->j, 1);   /* a selecao de saves mostra o estado atual */
    }
    a->gravar = 1;
}

static void animar(App *a, float dt)
{
    a->aperto -= dt * 7; if (a->aperto < 0) a->aperto = 0;
    a->tremor -= dt * 4; if (a->tremor < 0) a->tremor = 0;
    a->aviso_t -= dt;
    a->fogo += ((a->j.frenesi > 0 ? 1.0f : 0.0f) - a->fogo) * (dt * 5 > 1 ? 1 : dt * 5);
    for (int i = 0; i < NPART; i++) {
        Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        p->vida -= dt;
        p->vy += 900 * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
    }
    for (int i = 0; i < NFLUT; i++)
        if (a->flut[i].vida > 0) { a->flut[i].vida -= dt * 1.1f; a->flut[i].y -= 80 * dt; }
}

/* abertura: a moeda leva cliques cada vez mais rapidos, racha e estoura */
static void abertura(App *a, unsigned novo, float dt)
{
    a->intro_t -= dt;
    float t = INTRO_DUR - a->intro_t;
    if (t > 0.5f && (novo & (C_A | C_START))) { a->intro_t = 0; }
    if (a->intro_t <= 0) {                 /* limpa os efeitos antes do jogo */
        memset(a->part, 0, sizeof a->part);
        memset(a->flut, 0, sizeof a->flut);
        a->aperto = a->tremor = 0;
        a->lobby = 1; a->lobby_sel = 0;
        return;
    }
    if (!a->estourou && t >= INTRO_ESTOURO) {
        a->estourou = 1;
        a->eventos = EV_PRESTIGIO | EV_PEPITA;      /* som e vibracao */
        memset(a->flut, 0, sizeof a->flut);
        espalhar(a, 640, 320, 100, 0);
        espalhar(a, 640, 320, 40, 1);
        for (int i = 0; i < NPART; i++) {
            Part *p = &a->part[i];
            p->vx *= 2.2f; p->vy *= 1.8f; p->tam *= 2.0f; p->vida += 0.8f;
        }
    } else if (!a->estourou && t >= a->intro_prox) {
        float k = t / INTRO_ESTOURO;
        a->intro_prox = t + 0.46f - 0.40f * k;
        a->aperto = 1;
        a->tremor = k;
        a->eventos = EV_CLIQUE;
        espalhar(a, 640, 320, 3 + (int)(k * 5), 0);
        flutuar(a, 500 + acaso(a) * 280, 170 + acaso(a) * 90, "+1", 0);
    }
    animar(a, dt);
}

/* mapa de mundos: esquerda/direita escolhem, A vai para o mundo, B ou BACK fecham */
static void mapa_passo(App *a, unsigned novo, float dt)
{
    if (novo & (C_B | C_BACK | C_START)) { a->mapa = 0; return; }
    if (novo & (C_ESQ | C_CIMA | C_LB)) a->mapa_sel = (a->mapa_sel + 4) % 5;
    if (novo & (C_DIR | C_BAIXO | C_RB)) a->mapa_sel = (a->mapa_sel + 1) % 5;
    if (novo & C_A) {
        int m = a->mapa_sel;
        if (!jogo_mundo_aberto(&a->j, m)) {
            a->eventos |= EV_NEGADO;
            a->mapa_neg = 0.4f;
        } else {
            int mudou = m != a->j.mundo;
            jogo_ir_mundo(&a->j, m);
            a->mapa = 0;
            if (mudou) {
                a->gravar = 1;
                memset(a->part, 0, sizeof a->part);
                if (m == 4) avisar(a, TR("MUNDO CELESTIAL", "MUNDO CELESTIAL"), TR("Colete estrelas e expanda sua constelação", "Recolecta estrellas y expande tu constelación"));
                else if (m == 3) avisar(a, TR("MUNDO AQUÁTICO", "MUNDO ACUÁTICO"), TR("Cultive corais no fundo do oceano", "Cultiva corales en el fondo del océano"));
                else if (m == 2) avisar(a, TR("MUNDO DA LAVA", "MUNDO DE LAVA"), TR("Cada máquina de lava dá +2% de cristal", "Cada máquina de lava da +2% de cristal"));
                else if (m == 1) avisar(a, TR("MUNDO DO CRYSTAL", "MUNDO DE CRISTAL"), TR("Cada máquina de cristal dá +2% de ouro", "Cada máquina de cristal da +2% de oro"));
                else avisar(a, TR("MUNDO DA MOEDA", "MUNDO DE LA MONEDA"), TR("De volta à mina de ouro", "De vuelta a la mina de oro"));
            }
        }
    }
    (void)dt;
}

/* tela Configuracoes (a partir do lobby): musica, efeitos, idioma, restaurar padroes, voltar */
static void config_passo(App *a, unsigned novo)
{
    int *sel = &a->config_sel;
    if (novo & (C_B | C_BACK | C_START)) { a->config = 0; a->gravar = 1; return; }
    if (novo & C_CIMA) *sel = *sel == 0 ? 4 : *sel >= 3 ? 2 : *sel - 1;
    if (novo & C_BAIXO) *sel = *sel >= 3 ? 0 : *sel == 2 ? 3 : *sel + 1;
    if ((novo & (C_ESQ | C_DIR)) && *sel >= 3) *sel = 7 - *sel;
    unsigned mudar = novo & (C_A | ((*sel < 3) ? (C_ESQ | C_DIR) : 0));
    if (!mudar) return;
    a->eventos |= EV_CLIQUE;
    if (*sel == 0) a->j.musica ^= 1;
    else if (*sel == 1) a->j.efeitos ^= 1;
    else if (*sel == 2) { a->j.idioma ^= 1; g_idioma = a->j.idioma; }
    else if (*sel == 3) { a->j.efeitos = a->j.musica = a->j.vibracao = 1; a->j.idioma = 0; g_idioma = 0; }
    else a->config = 0;
    a->gravar = 1;
}

/* lobby: Jogar, Ranking, Configuracoes, Creditos, Sair */
static void lobby_passo(App *a, unsigned novo, float dt)
{
    if (a->pausa) {
        pausa(a, novo);
        return;
    }
    if (a->creditos) {                   /* tela Creditos: qualquer botao de voltar fecha */
        if (novo & (C_A | C_B | C_BACK | C_START)) { a->creditos = 0; a->eventos |= EV_CLIQUE; }
        return;
    }
    if (a->config) { config_passo(a, novo); return; }
    if (a->tela_saves) {
        if (novo & (C_B | C_BACK)) { a->tela_saves = 0; return; }
        if (novo & (C_CIMA | C_ESQ | C_LB)) a->save_sel = (a->save_sel + 2) % 3;
        if (novo & (C_BAIXO | C_DIR | C_RB)) a->save_sel = (a->save_sel + 1) % 3;
        if (novo & C_A) a->slot_pedido = a->save_sel + 1;
        return;
    }
    if (a->ranking) { ranking_passo(a, novo); return; }
    if (a->mapa) {
        int antes = a->j.mundo;
        if ((a->mapa_neg -= dt) < 0) a->mapa_neg = 0;
        mapa_passo(a, novo, dt);
        if (!a->mapa && (novo & C_A) && (a->j.mundo != antes || a->mapa_sel == a->j.mundo)) a->lobby = 0;
        return;
    }
    if (novo & C_CIMA) a->lobby_sel = (a->lobby_sel + 4) % 5;
    if (novo & C_BAIXO) a->lobby_sel = (a->lobby_sel + 1) % 5;
    if ((novo & C_A) && a->lobby_sel == 1) novo = (novo & ~(unsigned)C_A) | C_Y;   /* botao Ranking = Y */
    if (novo & C_Y) { abrir_ranking(a); return; }   /* ranking mundial */
    if (!(novo & C_A)) return;
    a->eventos |= EV_CLIQUE;
    if (a->lobby_sel == 0) { a->tela_saves = 1; a->save_sel = 0; }
    else if (a->lobby_sel == 2) { a->config = 1; a->config_sel = 0; }
    else if (a->lobby_sel == 3) a->creditos = 1;
    else { a->gravar = 1; a->sair = 1; }
}

void app_passo(App *a, unsigned seg, unsigned novo, float dt)
{
    a->t += dt;
    g_idioma = a->j.idioma;
    a->eventos = 0;
    a->salvo_t -= dt;
    if (a->intro_t > 0) { abertura(a, novo, dt); return; }

    /* Atualizacao: a pergunta fica sobre o jogo. Durante o download o jogo espera;
       depois de baixar, A manda iniciar o novo default.xex. */
    {
        int u = atualizador_estado();
        if (u == ATU_DISPONIVEL && !a->update_oculto) {
            if (novo & C_A) atualizador_baixar();
            else if (novo & (C_B | C_BACK)) a->update_oculto = 1;
            return;
        }
        if (u == ATU_BAIXANDO) return;
        if (u == ATU_PRONTO) { if (novo & C_A) a->update_reabrir = 1; return; }
        if (u == ATU_ERRO_DOWNLOAD && !a->update_oculto) {
            if (novo & (C_A | C_B | C_BACK)) a->update_oculto = 1;
            return;
        }
    }
    if (a->lobby) {                      /* o jogo segue rendendo atras do lobby */
        lobby_passo(a, novo, dt);
        if (!a->lobby) {                 /* saiu do lobby: limpa o clique animado */
            memset(a->flut, 0, sizeof a->flut);
            a->aperto = 0; a->lobby_fase = 0;
        } else {                         /* a mao bate na moeda e saem os +1 (so visual) */
            float antes = a->lobby_fase;
            a->lobby_fase += dt;
            if (a->lobby_fase >= LOBBY_CICLO) a->lobby_fase -= LOBBY_CICLO * (int)(a->lobby_fase / LOBBY_CICLO);
            if ((antes < LOBBY_BATE && a->lobby_fase >= LOBBY_BATE) || (a->lobby_fase < antes && LOBBY_BATE <= a->lobby_fase)) {
                a->aperto = 1;
                flutuar(a, 390 + acaso(a) * 70, 300 + acaso(a) * 30, "+1", 0);
                flutuar(a, 480 + acaso(a) * 90, 335 + acaso(a) * 40, "+1", 0);
            }
        }
        unsigned ev = a->eventos;
        jogo_passo(&a->j, dt);
        a->eventos = ev | (a->j.eventos & ~(unsigned)(EV_CONQUISTA | EV_MISSAO));
        a->j.eventos = 0;
        animar(a, dt);
        return;
    }
    if (a->volta) {                      /* "bem-vindo de volta": o jogo espera */
        if (a->volta == 1) { a->eventos |= EV_CONQUISTA; a->volta = 2; }
        else if (novo & (C_A | C_B | C_START)) a->volta = 0;
        animar(a, dt);
        return;
    }
    if (a->ranking) { ranking_passo(a, novo); animar(a, dt); return; }   /* aberto pela pausa: o jogo espera */
    if (a->pausa) { pausa(a, novo); return; }
    if (a->mapa) {                       /* o jogo segue produzindo com o mapa aberto */
        unsigned ev = a->eventos;
        if ((a->mapa_neg -= dt) < 0) a->mapa_neg = 0;
        mapa_passo(a, novo, dt);
        jogo_passo(&a->j, dt);
        a->eventos |= ev | a->j.eventos;
        a->j.eventos = 0;
        animar(a, dt);
        return;
    }
    if (novo & C_START) { a->pausa = 1; a->pausa_sel = 0; a->gravar = 1; return; }

    if (novo & C_BACK) { a->mapa = 1; a->mapa_sel = a->j.mundo; return; }
    if (novo & (C_A | C_RT | C_LT)) clicar(a);
    if (novo & C_B) a->qtd = (a->qtd + 1) % 4;
    if (a->j.pod[P_AUTO] && (seg & (C_A | C_RT | C_LT))) {
        a->auto_t += dt;
        while (a->auto_t >= 0.125f) { a->auto_t -= 0.125f; clicar(a); }
    } else a->auto_t = 0;

    if (novo & C_LB) a->aba = (a->aba + NABAS - 1) % NABAS;
    if (novo & C_RB) a->aba = (a->aba + 1) % NABAS;
    if (novo & C_ESQ) a->aba = (a->aba + NABAS - 1) % NABAS;
    if (novo & C_DIR) a->aba = (a->aba + 1) % NABAS;

    int dir = (seg & C_CIMA) ? -1 : (seg & C_BAIXO) ? 1 : 0;
    if (novo & (C_CIMA | C_BAIXO)) { mover(a, dir); a->repetir = 0.35f; }
    else if (dir) {
        if ((a->repetir -= dt) <= 0) { mover(a, dir); a->repetir = 0.09f; }
    }

    if (novo & C_X) {
        if (a->aba == ABA_GARIMPO) {
            jogo_comprar_lote(&a->j, a->j.mundo, a->sel[ABA_GARIMPO], QTD_N[a->qtd]);
        }
        if (a->aba == ABA_PODERES && a->sel[ABA_PODERES] >= NPODX + (a->j.mundo == 2 ? NPODL : (a->j.mundo == 3 || a->j.mundo == 4) ? NPODC : a->j.mundo ? NPODC : NPOD)) a->sel[ABA_PODERES] = a->rolagem[ABA_PODERES] = 0;
        if (a->aba == ABA_PODERES) {
            if (a->sel[ABA_PODERES] >= (a->j.mundo == 0 ? NPOD : NPODC)) jogo_comprar_podx(&a->j, a->sel[ABA_PODERES] - (a->j.mundo == 0 ? NPOD : NPODC));
            else if (a->j.mundo == 4) jogo_comprar_poda(&a->j, a->sel[ABA_PODERES]);
            else if (a->j.mundo == 3) jogo_comprar_podw(&a->j, a->sel[ABA_PODERES]);
            else if (a->j.mundo == 2) jogo_comprar_podl(&a->j, a->sel[ABA_PODERES]);
            else if (a->j.mundo == 1) jogo_comprar_podc(&a->j, a->sel[ABA_PODERES]);
            else jogo_comprar_poder(&a->j, a->sel[ABA_PODERES]);
        }
        if (a->aba == ABA_OFFLINE && jogo_comprar_afk(&a->j, a->sel[ABA_OFFLINE] ? 1 : 0)) {
            avisar(a, TR("MELHORIA OFFLINE!", "¡MEJORA OFFLINE!"),
                   a->sel[ABA_OFFLINE] ? TR("Mais produção enquanto você está fora", "Más producción mientras estás fuera")
                                       : TR("Você pode ficar fora por mais tempo", "Puedes estar fuera por más tiempo"));
            espalhar(a, MX, MY, 30, 0);
            a->gravar = 1;
        }
        if (a->aba == ABA_COFRE && jogo_comprar_macica(&a->j)) {
            char s[96];
            snprintf(s, sizeof s, TR("Moeda de %s liberada. Ouro x2!", "Moneda de %s desbloqueada. ¡Oro x2!"), NOME(MOEDAS[a->j.macicas]));
            avisar(a, TR("BARRA MACIÇA!", "¡LINGOTE MACIZO!"), s);
            espalhar(a, MX, MY, 60, 0);
            a->gravar = 1;
        }
        if (a->aba == ABA_MISSOES) {
            Bau b;
            if (jogo_bau_abrir(&a->j, a->sel[ABA_MISSOES], &b)) {
                char s[96], n[32];
                if (b.especial) {
                    avisar(a, TR("BAÚ ESPECIAL!", "¡COFRE ESPECIAL!"), TR("3 barras do Cofre e 2 h de produção", "3 lingotes del Cofre y 2 h de producción"));
                } else if (b.escolha) {
                    avisar(a, TR("BAÚ DIÁRIO!", "¡COFRE DIARIO!"), TR("+1 barra do Cofre (+5% de ouro para sempre)", "+1 lingote del Cofre (+5% de oro para siempre)"));
                } else {
                    formatar(b.ouro, n, sizeof n);
                    snprintf(s, sizeof s, TR("%d min de produção: +%s de ouro", "%d min de producción: +%s de oro"), (int)(b.segundos / 60), n);
                    avisar(a, TR("BAÚ DIÁRIO!", "¡COFRE DIARIO!"), s);
                }
                espalhar(a, 916, 520, b.especial ? 90 : 60, 0);
                a->gravar = 1;
            }
        }
        if (a->aba == ABA_PRESTIGIO && !jogo_barras_ganhas(&a->j)) a->j.eventos |= EV_NEGADO;
        if (a->aba == ABA_ASCENSAO && !jogo_estrelas_ganhas(&a->j)) a->j.eventos |= EV_NEGADO;
    }
    if (a->aba == ABA_PRESTIGIO && (seg & C_X) && jogo_barras_ganhas(&a->j)) {
        if ((a->segurar_x += dt) >= 2.0f) {
            jogo_prestigiar(&a->j);
            a->segurar_x = -1000;   /* so de novo depois de soltar */
            a->gravar = 1;
            if (a->j.prestigios == PRESTIGIOS_COFRE) avisar(a, TR("COFRE E MUNDO DE CRISTAL!", "¡COFRE Y MUNDO DE CRISTAL!"), TR("Aperte BACK para ir ao Mundo de Cristal", "Pulsa BACK para ir al Mundo de Cristal"));
            else avisar(a, TR("PRESTÍGIO!", "¡PRESTIGIO!"), TR("Suas barras de ouro aumentam tudo", "Tus lingotes de oro lo aumentan todo"));
            espalhar(a, MX, MY, 60, 0);
        }
    } else if (a->aba == ABA_ASCENSAO && (seg & C_X) && jogo_estrelas_ganhas(&a->j)) {
        if ((a->segurar_x += dt) >= ASC_SEGURAR) {
            uint32_t antes = a->j.estrelas;
            jogo_ascender(&a->j);
            a->segurar_x = -1000;
            a->gravar = 1;
            a->lava_avisada = 0;
            a->mapa = 0; a->aba = ABA_GARIMPO;
            memset(a->sel, 0, sizeof a->sel); memset(a->rolagem, 0, sizeof a->rolagem);
            memset(a->part, 0, sizeof a->part); memset(a->flut, 0, sizeof a->flut);
            if (antes < ESTRELAS_FINAL && a->j.estrelas >= ESTRELAS_FINAL)
                avisar(a, TR("COROA ETERNA!", "¡CORONA ETERNA!"), TR("Você chegou ao topo. O jogo continua!", "Llegaste a la cima. ¡El juego continúa!"));
            else
                avisar(a, TR("ASCENSÃO!", "¡ASCENSIÓN!"), TR("As estrelas aumentam tudo para sempre", "Las estrellas lo aumentan todo para siempre"));
            espalhar(a, MX, MY, 80, 0);
            a->tremor = 1;
        }
    } else a->segurar_x = 0;

    if ((novo & C_Y) && jogo_pegar_pepita(&a->j)) {
        char n[24], s[96];
        espalhar(a, (float)a->j.pepita_x, (float)a->j.pepita_y, 30, 1);
        switch (a->j.premio) {
        case PR_OURO: case PR_TESOURO:
            formatar(a->j.ultima_pepita, n, sizeof n);
            snprintf(s, sizeof s, TR("Você ganhou %s de %s", "Ganaste %s de %s"), n,
                     a->j.mundo == 2 ? "lava" : a->j.mundo == 1 ? "cristal" : TR("ouro", "oro"));
            avisar(a, a->j.premio == PR_TESOURO ? (a->j.mundo ? TR("GEODO x10!", "¡GEODA x10!") : TR("TESOURO x10!", "¡TESORO x10!")) : a->j.mundo == 4 ? TR("ESTRELA!", "¡ESTRELLA!") : a->j.mundo == 3 ? TR("ALGA!", "¡ALGA!") : a->j.mundo == 2 ? TR("MAGMA!", "¡MAGMA!") : a->j.mundo ? TR("CRISTAL!", "¡CRISTAL!") : TR("PEPITA!", "¡PEPITA!"), s);
            break;
        case PR_RESSONANCIA: avisar(a, TR("RESSONÂNCIA!", "¡RESONANCIA!"), TR("Produção de cristal x15 por 20 segundos", "Producción de cristal x15 por 20 segundos")); break;
        case PR_CALOR:   avisar(a, TR("SUPERAQUECIMENTO!", "¡SOBRECALENTAMIENTO!"), TR("Calor enche 6x mais rápido por 15 segundos", "El calor sube 6x más rápido por 15 segundos")); break;
        case PR_ERUPCAO: break;  /* o aviso de erupcao ja aparece */
        case PR_FRENESI: avisar(a, TR("FRENESI x7!", "¡FRENESÍ x7!"), TR("Produção e clique x7 por 20 segundos", "Producción y clic x7 por 20 segundos")); break;
        case PR_FURIA:   avisar(a, TR("FÚRIA DA PICARETA!", "¡FURIA DEL PICO!"), TR("Clique x25 por 15 segundos", "Clic x25 por 15 segundos")); break;
        case PR_CRITICO: avisar(a, TR("MIRA PERFEITA!", "¡PUNTERÍA PERFECTA!"), TR("Todo clique é crítico por 15 segundos", "Todo clic es crítico por 15 segundos")); break;
        case PR_PROMO:   avisar(a, TR("PROMOÇÃO!", "¡OFERTA!"), TR("Máquinas pela metade do preço por 20 segundos", "Máquinas a mitad de precio por 20 segundos")); break;
        }
    }

    jogo_passo(&a->j, dt);
    a->eventos = a->j.eventos;
    a->j.eventos = 0;
    if (a->eventos & EV_ERUPCAO) {
        char n[24], s[96];
        formatar(a->j.ultima_erupcao, n, sizeof n);
        snprintf(s, sizeof s, TR("+%s de lava!", "¡+%s de lava!"), n);
        avisar(a, TR("ERUPÇÃO!", "¡ERUPCIÓN!"), s);
        espalhar(a, MX, MY, 70, 0);
        a->tremor = 1;
    }
    if (!a->lava_avisada && jogo_lava_aberto(&a->j)) {
        a->lava_avisada = 1;
        if (!jogo_magma_run(&a->j)) {
            avisar(a, TR("O VULCÃO DESPERTOU!", "¡EL VOLCÁN DESPERTÓ!"), TR("Aperte BACK para ir ao Mundo de Lava", "Pulsa BACK para ir al Mundo de Lava"));
            a->eventos |= EV_PRESTIGIO;
        }
    }
    if ((a->eventos & EV_MISSAO) && a->j.ultima_missao >= 0) {
        if (jogo_bau_pronto(&a->j))
            avisar(a, TR("BAÚ DIÁRIO PRONTO!", "¡COFRE DIARIO LISTO!"), TR("Abra na aba Missões", "Ábrelo en la pestaña Misiones"));
        else {
            char nm[64];
            int t;
            jogo_missao(&a->j, a->j.ultima_missao, &t, NULL, NULL);
            snprintf(nm, sizeof nm, "%s", missao_nome(t));
            avisar(a, TR("MISSÃO CUMPRIDA!", "¡MISIÓN CUMPLIDA!"), nm);
        }
        espalhar(a, MX, MY, 24, 0);
    }
    if (a->j.dia_nova && a->aviso_t <= 0) {    /* espera o aviso anterior (ex.: jogo carregado) sumir */
        a->j.dia_nova = 0;
        avisar(a, TR("MISSÕES DIÁRIAS!", "¡MISIONES DIARIAS!"), TR("Veja a aba Missões (LB/RB)", "Mira la pestaña Misiones (LB/RB)"));
        a->eventos |= EV_MISSAO;
    }
    if (a->eventos & EV_CONQUISTA)
    {
        const Conquista *c = &CONQ[a->j.ultima_conquista];
        char rc[40], sub[96];
        conq_recompensa(c, rc, sizeof rc);
        snprintf(sub, sizeof sub, c->rec ? "%s  (+%d%%  |  %s)" : "%s  (+%d%%)", NOME(*c), c->pts, rc);
        avisar(a, TR("CONQUISTA DESBLOQUEADA", "LOGRO DESBLOQUEADO"), sub);
    }

    animar(a, dt);
}

/* ---------- desenho ---------- */
static uint32_t alfa(uint32_t c, float a)
{
    if (a < 0) a = 0;
    if (a > 1) a = 1;
    return (c & 0xFFFFFF) | (uint32_t)((c >> 24) * a) << 24;
}

static void sombra(float x, float y, float px, uint32_t c, int al, const char *s)
{
    txt(x + 2, y + 3, px, alfa(0xC0000000, (c >> 24) / 255.0f), al, s);
    txt(x, y, px, c, al, s);
}

static void botao(float x, float y, const char *letra, uint32_t cor, const char *texto, float *fim)
{
    float lw = txt_larg(18, letra), w = lw > 14 ? lw + 14 : 28;
    caixa(x, y, w, 28, 14, cor);
    txt(x + w / 2, y + 4, 18, 0xFFFFFFFF, 1, letra);
    txt(x + w + 8, y + 4, 18, 0xFFE8E4F0, 0, texto);
    if (fim) *fim = x + w + 8 + txt_larg(18, texto) + 26;
}

/* frenesi: a tela pega fogo. Chamas no pe da tela (atras de tudo) e, por cima, brasa subindo,
   um clarao vermelho nas bordas e um leve tom quente. Sobe e desce suave com a->fogo. */
static float tremeluz(float x)         /* 0..1, varia sem repetir de forma obvia */
{
    return 0.5f + 0.5f * sinf(x) * cosf(x * 0.73f + 1.3f);
}

static void fogo_fundo(const App *a)
{
    float k = a->fogo;
    if (k < 0.02f) return;
    for (int i = 0; i < 21; i++) {
        float x0 = i * 64.0f - 10;
        float h = (190 + 170 * tremeluz(a->t * 3.3f + i * 1.9f)) * k;
        for (int s = 0; s < 5; s++) {
            float u = s / 4.0f;                                    /* 0 base ... 1 ponta */
            float tam = (150 - 96 * u) * (0.55f + 0.45f * k);
            float x = x0 + 32 + sinf(a->t * 6.0f + i * 0.9f + u * 2.4f) * 18 * u;
            float y = 740 - u * h;
            uint32_t c = u < 0.3f ? 0xFFFFE266 : u < 0.65f ? 0xFFFF8A22 : 0xFFE0300E;
            spr(S_BRILHO, x - tam / 2, y - tam / 2, tam, tam, alfa(c, (1.0f - 0.45f * u) * k));
        }
    }
}

static void fogo_frente(const App *a)
{
    float k = a->fogo;
    if (k < 0.02f) return;
    float pulso = 0.75f + 0.25f * sinf(a->t * 9.0f);
    ret(0, 0, 1280, 720, alfa(0x30FF2400, k * pulso));            /* tom quente em tudo */
    for (int i = 0; i < 6; i++) {                                 /* clarao nas bordas */
        float v = (0.42f - i * 0.07f) * k * pulso, e = i * 16.0f, l = 16.0f;
        uint32_t c = alfa(0xFFFF4A10, v);
        ret(e, 0, l, 720, c);
        ret(1280 - e - l, 0, l, 720, c);
        ret(e + l, e, 1280 - 2 * (e + l), l, c);
        ret(e + l, 720 - e - l, 1280 - 2 * (e + l), l, alfa(0xFFFFB020, v));
    }
    for (int i = 0; i < 28; i++) {                                /* brasas subindo */
        float vel = 70 + (i % 5) * 38;
        float y = 760 - fmodf(a->t * vel + i * 97.0f, 800);
        float x = (float)((i * 173) % 1280) + sinf(a->t * 2.1f + i) * 34;
        float s = 4.0f + (i % 3) * 2.5f;
        spr(S_BOLA, x, y, s, s, alfa(i % 2 ? 0xFFFFC040 : 0xFFFF7A20, 0.85f * k));
    }
}

/* Peixe de lado. dir = +1 nada para a direita, -1 para a esquerda: a cabeca (olho) fica sempre na frente e a cauda atras. */
static void peixe(float t, float x, float y, float L, int dir, uint32_t cor, uint32_t cor2, float fase, float al)
{
    float h = L * 0.52f, cy = y + h * 0.5f;
    float cauda_x = dir > 0 ? x + L * 0.10f : x + L * 0.90f;          /* base da cauda, na traseira */
    float ponta = cauda_x - dir * L * 0.36f;                          /* a cauda aponta para tras */
    float bate = sinf(t * 9.0f + fase) * L * 0.10f;
    tri(cauda_x, cy, ponta, cy - L * 0.21f + bate, ponta, cy + L * 0.21f + bate, alfa(cor2, al));
    tri(x + L * 0.32f, y + h * 0.10f, x + L * 0.48f, y - L * 0.17f, x + L * 0.70f, y + h * 0.10f, alfa(cor2, al));   /* nadadeira de cima */
    spr(S_BOLA, x, y, L, h, alfa(cor, al));
    spr(S_BOLA, x + L * 0.12f, y + h * 0.52f, L * 0.76f, h * 0.40f, alfa(0xFFFFFFFF, al * 0.28f));                    /* barriga clara */
    float ex = dir > 0 ? x + L * 0.70f : x + L * 0.17f, es = L * 0.14f;
    spr(S_BOLA, ex, y + h * 0.22f, es, es, alfa(0xFFFFFFFF, al));
    spr(S_BOLA, ex + (dir > 0 ? es * 0.38f : es * 0.12f), y + h * 0.22f + es * 0.2f, es * 0.55f, es * 0.55f, alfa(0xFF06202E, al));
}

/* Agua-viva: sino que pulsa e tentaculos que balancam. */
static void agua_viva(float t, float x, float y, float tam, float fase, uint32_t cor, float al)
{
    float p = 1.0f + 0.10f * sinf(t * 2.2f + fase);
    float w = tam * p, h = tam * 0.62f / p;
    spr(S_BRILHO, x - tam * 0.5f, y - tam * 0.45f, tam * 2.0f, tam * 1.6f, alfa(cor, al * 0.35f));
    for (int k = 0; k < 5; k++) {
        float bx = x + tam * (0.18f + k * 0.16f);
        float sw = sinf(t * 1.6f + fase + k * 0.9f) * tam * 0.10f;
        risco(bx, y + h * 0.55f, bx + sw, y + h * 0.55f + tam * 0.55f, 2.0f, alfa(cor, al * 0.55f));
        risco(bx + sw, y + h * 0.55f + tam * 0.55f, bx - sw * 0.6f, y + h * 0.55f + tam * 0.95f, 1.5f, alfa(cor, al * 0.35f));
    }
    spr(S_BOLA, x + tam * 0.5f - w * 0.5f, y, w, h, alfa(cor, al));
    spr(S_BOLA, x + tam * 0.5f - w * 0.32f, y + h * 0.12f, w * 0.64f, h * 0.45f, alfa(0xFFFFFFFF, al * 0.30f));
}

static void alga(float t, float x, float base, float altura, float esp, uint32_t cor, float fase, float al)
{
    float px = x, py = base;
    for (int k = 1; k <= 5; k++) {
        float u = k / 5.0f;
        float nx = x + sinf(t * 0.9f + fase + u * 2.2f) * 20.0f * u;
        float ny = base - altura * u;
        risco(px, py, nx, ny, esp * (1.0f - 0.55f * u), alfa(cor, al));
        px = nx; py = ny;
    }
}

/* Cenario do Mundo Aquatico, em camadas: luz da superficie, recife distante, cardume, aguas-vivas, fundo do mar e bolhas. */
static void fundo_aquatico(const App *a)
{
    float t = a->t;
    /* superficie e raios de luz */
    ret(0, 0, 1280, 46, 0x2860D8F0);
    ret(0, 46, 1280, 26, 0x1460D8F0);
    for (int i = 0; i < 9; i++) {
        float x = 60 + i * 150.0f, d = sinf(t * 0.35f + i) * 26.0f;
        risco(x, 0, x + d + 110, 520, 30, alfa(0xFF7FE6FF, 0.040f));
        risco(x + 40, 0, x + d + 130, 430, 12, alfa(0xFFB8F4FF, 0.045f));
    }
    /* recife distante (silhuetas azuis) */
    for (int i = 0; i < 7; i++) {
        float x = -40 + i * 215.0f, h = 70 + (i * 37 % 60);
        tri(x, 650, x + 70, 650 - h, x + 140, 650, 0x400A3C66);
        tri(x + 80, 650, x + 135, 650 - h * 0.7f, x + 200, 650, 0x340A3C66);
    }
    /* peixes ao longe: cardume pequeno + peixes maiores, todos de frente para onde nadam */
    for (int i = 0; i < 6; i++) {                       /* cardume (indo para a direita) */
        float x = fmodf(t * 34.0f + i * 38.0f, 1500.0f) - 140.0f;
        float y = 210 + (i % 3) * 22.0f + sinf(t * 1.6f + i * 0.7f) * 10.0f;
        peixe(t, x, y, 22, +1, 0xFF69C9E8, 0xFF3C9CC4, i * 0.8f, 0.45f);
    }
    for (int i = 0; i < 5; i++) {                       /* cardume 2 (indo para a esquerda) */
        float x = 1400.0f - fmodf(t * 28.0f + i * 40.0f + 300.0f, 1500.0f);
        float y = 410 + (i % 3) * 20.0f + sinf(t * 1.3f + i) * 9.0f;
        peixe(t, x, y, 20, -1, 0xFFB8E86A, 0xFF7BB844, i * 1.1f, 0.42f);
    }
    for (int i = 0; i < 4; i++) {                       /* peixes grandes, alternando o sentido */
        int dir = (i % 2) ? -1 : +1;
        float v = 22 + i * 6.0f, off = i * 380.0f;
        float p = fmodf(t * v + off, 1600.0f);
        float x = dir > 0 ? p - 160.0f : 1440.0f - p;
        float y = 150 + i * 95.0f + sinf(t * 0.9f + i * 1.7f) * 18.0f;
        static const uint32_t C1[4] = { 0xFFFF9A3C, 0xFF5CD2C8, 0xFFFFD25A, 0xFFE57BC8 };
        static const uint32_t C2[4] = { 0xFFD2601C, 0xFF2E9C9A, 0xFFD49A24, 0xFFB04A9C };
        peixe(t, x, y, 46 + (i % 2) * 14.0f, dir, C1[i], C2[i], i * 1.9f, 0.62f);
    }
    /* aguas-vivas */
    agua_viva(t, 430, 150 + sinf(t * 0.5f) * 28.0f, 58, 0.0f, 0xFFE59AF2, 0.40f);
    agua_viva(t, 760, 300 + sinf(t * 0.42f + 2.0f) * 34.0f, 44, 2.3f, 0xFF9AD8FF, 0.36f);
    agua_viva(t, 90, 260 + sinf(t * 0.37f + 4.0f) * 26.0f, 36, 4.1f, 0xFFB8A0FF, 0.34f);
    /* fundo do mar: areia, pedras, algas, corais, conchas e estrela-do-mar */
    ret(0, 668, 1280, 52, 0xB0356E6E);
    ret(0, 668, 1280, 7, 0x80A8E0C8);
    for (int i = 0; i < 9; i++) {
        float x = -30 + i * 150.0f + (i % 3) * 24.0f, w = 90 + (i % 4) * 26.0f;
        spr(S_BOLA, x, 664, w, 34 + (i % 3) * 8.0f, 0xFF1D4F5C);
        spr(S_BOLA, x + w * 0.15f, 666, w * 0.55f, 14, 0x40A8E0F0);
    }
    for (int i = 0; i < 14; i++) {
        float x = (i < 7 ? 8.0f + i * 26.0f : 1090.0f + (i - 7) * 26.0f);
        alga(t, x, 700, 120 + (i * 29 % 70), 8 + (i % 3) * 2.0f, (i % 2) ? 0xFF1FB488 : 0xFF159C79, i * 0.8f, 0.60f);
    }
    for (int i = 0; i < 5; i++)
        alga(t, 330 + i * 130.0f, 704, 70 + (i * 17 % 40), 6, 0xFF2EC69A, 3.0f + i, 0.42f);
    coral_icone(t, 18, 555, 104, 0.62f);
    coral_icone(t + 1.4f, 505, 586, 84, 0.50f);
    coral_icone(t + 2.1f, 1140, 575, 112, 0.58f);
    /* estrela-do-mar */
    for (int k = 0; k < 5; k++) {
        float ang = k * 1.2566f + 0.3f, cx = 760, cy = 690;
        risco(cx, cy, cx + cosf(ang) * 17, cy + sinf(ang) * 17, 7, 0xFFFF8A5C);
    }
    spr(S_BOLA, 754, 684, 12, 12, 0xFFFFB08A);
    /* conchas */
    spr(S_BOLA, 620, 692, 20, 14, 0xFFF4DCC8);
    spr(S_BOLA, 626, 694, 8, 8, 0xFFE8B8A0);
    spr(S_BOLA, 1010, 696, 16, 11, 0xFFF4DCC8);
    /* bolhas e particulas */
    for (int i = 0; i < 18; i++) {
        float y = 650 - fmodf(t * (25 + i % 4 * 9) + i * 43, 600);
        float x = (float)((i * 83) % 1240) + 20 + sinf(t * 0.9f + i) * 8;
        float z = 3 + (i % 3) * 3;
        spr(S_BOLA, x, y, z, z, alfa(0xFF9CEBFF, 0.30f + 0.38f * fabsf(sinf(t + i))));
        spr(S_BOLA, x + z * 0.2f, y + z * 0.15f, z * 0.3f, z * 0.3f, alfa(0xFFFFFFFF, 0.55f));
    }
    for (int i = 0; i < 24; i++) {
        float x = fmodf(i * 211.0f + t * (4 + i % 5), 1280.0f), y = 60 + (i * 97 % 560) + sinf(t * 0.6f + i) * 6;
        spr(S_BRILHO, x, y, 7, 7, alfa(0xFFCFF6FF, 0.16f + 0.14f * sinf(t * 1.3f + i)));
    }
}

static void fundo(const App *a)
{
    int w = a->j.mundo;
    for (int i = 0; i < 18; i++) {
        float k = i / 17.0f;
        uint32_t r = (uint32_t)(40 - 24 * k), g = (uint32_t)(24 - 14 * k), b = (uint32_t)(52 - 30 * k);
        if (w == 1) { r=(uint32_t)(14-8*k); g=(uint32_t)(36-20*k); b=(uint32_t)(62-34*k); }
        if (w == 2) { r=(uint32_t)(64-40*k); g=(uint32_t)(20-12*k); b=(uint32_t)(14-9*k); }
        if (w == 3) { r=(uint32_t)(5+3*k); g=(uint32_t)(38+14*k); b=(uint32_t)(70+38*k); }
        if (w == 4) { r=(uint32_t)(15-7*k); g=(uint32_t)(12-5*k); b=(uint32_t)(54+35*k); }
        ret(-80, i * 40.0f - (i == 0 ? 60 : 0), 1440, i == 0 ? 101 : i == 17 ? 100 : 41, 0xFF000000 | r << 16 | g << 8 | b);
    }
    if (w == 3) {
        fundo_aquatico(a);
    } else if (w == 4) {
        /* Reino celestial: ceu violeta, nuvens e uma ilha suspensa ao fundo. */
        for(int i=0;i<24;i++) {
            float x=(float)((i*211)%1380)-50.0f;
            float y=90.0f+(i%6)*78.0f+sinf(a->t*0.22f+i)*8.0f;
            float z=52.0f+(i%4)*18.0f;
            uint32_t c=(i%2)?0xFF9A8BEA:0xFFD4C8FF;
            spr(S_BOLA,x,y,z*1.8f,z*0.62f,alfa(c,0.12f));
        }
        /* Ilha flutuante distante, desenhada em camadas. */
        tri(28,330,230,288,448,330,0xFF6D63A8);
        tri(28,330,448,330,370,365,0xFF403B78);
        tri(100,331,230,305,360,331,0xFFB9A875);
        tri(360,331,448,330,370,365,0xFF514A88);
        ret(102,318,255,13,0xFF597F68);
        for(int i=0;i<5;i++) {
            float x=370+i*13.0f, h=34+(i%2)*16;
            ret(x,278-h,9,h,0xFFCEC6F2);
            tri(x-7,278-h,x+4,260-h,x+16,278-h,0xFFFFE5A0);
        }
        ret(404,248,14,70,0xFFDED4F7);
        tri(399,248,411,222,423,248,0xFFFFE9B0);
        /* Estrelas cintilantes e riscos de meteoros. */
        for(int i=0;i<38;i++) {
            float x=(float)((i*149)%1260)+8.0f;
            float y=(float)((i*71)%640)+12.0f;
            float z=2+(i%3)*2;
            float al=0.28f+0.58f*fabsf(sinf(a->t*1.8f+i));
            spr(S_BRILHO,x,y,z*3,z*3,alfa(0xFFE4D7FF,al));
        }
        for(int i=0;i<4;i++) {
            float x=fmodf(a->t*(42+i*9)+i*330.0f,1500.0f)-130.0f;
            float y=100+i*115.0f;
            risco(x,y,x+42,y-18,2,alfa(0xFFFFE7B0,0.50f));
        }
    } else {
        for (int i = 0; i < 26; i++) {
            float y = 760 - fmodf(a->t * (14 + i % 7 * 6) + i * 131, 800);
            float x = (float)((i * 193) % 1280) + sinf(a->t * 0.7f + i) * 18;
            float z = 3.0f + i % 4 * 2;
            spr(S_BOLA, x, y, z, z, w == 2 ? 0x70FF6020 : w ? 0x5080E8FF : 0x40FFD860);
        }
    }
    fogo_fundo(a);
}

static void lado_moeda(const App *a)
{
    const Jogo *j = &a->j;
    char n[32], s[96];
    float tx = a->tremor > 0 ? sinf(a->t * 90) * 7 * a->tremor : 0;
    int frenesi = j->frenesi > 0;

    int cr=j->mundo==1, lv=j->mundo==2, aq=j->mundo==3, ce=j->mundo==4;
    uint32_t cor=ce?0xFFB58AFF:aq?0xFF50D9E8:lv?0xFFFF6A20:cr?0xFF60CFFF:0xFFFFD860;
    double saldo=ce?j->astros:aq?j->corais:lv?j->magma:cr?j->cristal:j->ouro;
    double ps=ce?jogo_astro_por_segundo(j):aq?jogo_aqua_por_segundo(j):lv?jogo_lava_por_segundo(j):cr?jogo_cristal_por_segundo(j):jogo_por_segundo(j);
    double pc=ce?jogo_astro_por_clique(j):aq?jogo_aqua_por_clique(j):lv?jogo_lava_por_clique(j):cr?jogo_cristal_por_clique(j):jogo_por_clique(j);
    spr(S_BRILHO, MX - 280, MY - 280, 560, 560, frenesi ? 0x80FF6A20 : alfa(cor,0.42f));
    spr_rot(S_RAIOS, MX, MY, 520, a->t * 0.18f, alfa(cor,0.24f));
    spr_rot(S_RAIOS, MX, MY, 430, -a->t * 0.27f, alfa(cor,0.16f));

    sombra(MX, 28, 24, 0xFFFFE590, 1, ce?"MUNDO CELESTIAL":aq?"MUNDO AQUÁTICO":"GOLD CLICKER");
    formatar(floor(saldo), n, sizeof n);
    float px = 60;
    while (txt_larg(px, n) > 520) px -= 4;
    sombra(MX, 64, px, ce?ASTRO_TXT:aq?CORAL_TXT:lv?LAVA_TXT:cr?CRISTAL_TXT:OURO_TXT, 1, n);
    formatar(ps, n, sizeof n);
    if (ps > 0 && ps < 10) {
        snprintf(n, sizeof n, "%.1f", ps);
        for (char *c = n; *c; c++) if (*c == '.') *c = ',';
    }
    if(ce) snprintf(s,sizeof s,TR("de estrelas  |  %s por segundo","de estrellas  |  %s por segundo"),n);
    else if(aq) snprintf(s,sizeof s,TR("de corais  |  %s por segundo","de corales  |  %s por segundo"),n);
    else if (lv) snprintf(s, sizeof s, TR("de lava  |  %s por segundo", "de lava  |  %s por segundo"), n);
    else if (cr) snprintf(s, sizeof s, TR("de cristal  |  %s por segundo", "de cristal  |  %s por segundo"), n);
    else snprintf(s, sizeof s, TR("de ouro  |  %s por segundo", "de oro  |  %s por segundo"), n);
    sombra(MX, 134, 20, CINZA, 1, s);
    formatar(pc, n, sizeof n);
    snprintf(s, sizeof s, TR("+%s por clique", "+%s por clic"), n);
    sombra(MX, 160, 20, ce?0xFFE1CEFF:aq?0xFFA7F7FF:lv?0xFFFFC090:cr?0xFFB8F6FF:0xFFFFE590, 1, s);
    if (lv) {          /* barra da erupcao */
        caixa(150, 190, 300, 16, 8, 0xB0000000);
        if (j->calor > 0.02f) caixa(152, 192, 296 * j->calor, 12, 6, j->calor > 0.8f && fmodf(a->t, 0.3f) < 0.15f ? 0xFFFFE060 : 0xFFFF6A20);
        sombra(MX, 210, 15, 0xFFFFC090, 1, TR("ERUPÇÃO", "ERUPCIÓN"));
    }

    float lado = 330.0f * (1 - 0.07f * a->aperto) + sinf(a->t * 2.2f) * 4;
    spr(S_BOLA, MX - lado * 0.42f, MY + lado * 0.40f, lado * 0.84f, lado * 0.2f, 0x60000000);
    icone_mundo(j, a->t, MX - lado / 2 + tx, MY - lado / 2, lado, 1);

    for (int i = 0; i < NPART; i++) {
        const Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        if (p->tipo) pepita_mundo(j->mundo, a->t, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->vida * 2.5f);
        else icone_mundo(j, a->t, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->vida * 2.5f);
    }
    for (int i = 0; i < NFLUT; i++) {
        const Flut *f = &a->flut[i];
        if (f->vida <= 0) continue;
        sombra(f->x, f->y, f->crit ? 46 : 28, alfa(f->crit ? (cr ? 0xFF60E0FF : lv ? 0xFFFFE060 : 0xFFFF8A30) : 0xFFFFFFFF, f->vida * 2), 1, f->s);
    }

    caixa(110, 604, 380, 22, 11, 0xB0000000);
    if (j->combo > 0.02f)
        caixa(113, 607, 374 * j->combo, 16, 8, j->combo > 0.85f ? (cr ? 0xFF40A0FF : 0xFFFF6A30) : (cr ? 0xFF60E0FF : lv ? 0xFFFF8A3C : 0xFFF5B82E));
    snprintf(s, sizeof s, "COMBO x%.1f", jogo_mult_combo(j));
    sombra(MX, 580, 18, 0xFFFFFFFF, 1, s);
    if (frenesi) {
        snprintf(s, sizeof s, TR("FRENESI x7  %ds", "FRENESÍ x7  %ds"), (int)j->frenesi + 1);
        sombra(MX, 636, 30, 0xFFFF9A40, 1, s);
    }

    if (j->bonus_t > 0) {
        const char *nb = j->premio == PR_FURIA ? TR("FÚRIA x25", "FURIA x25") :
                         j->premio == PR_CRITICO ? TR("SÓ CRÍTICOS", "SOLO CRÍTICOS") :
                         j->premio == PR_RESSONANCIA ? TR("CRISTAL x15", "CRISTAL x15") :
                         j->premio == PR_CALOR ? TR("CALOR x6", "CALOR x6") : TR("MÁQUINAS -50%", "MÁQUINAS -50%");
        snprintf(s, sizeof s, "%s  %ds", nb, (int)j->bonus_t + 1);
        sombra(MX, frenesi ? 670 : 636, 26, 0xFF80E8FF, 1, s);
    }

    if (j->pepita_viva > 0) {
        float x = (float)j->pepita_x, y = (float)j->pepita_y + sinf(a->t * 6) * 8;
        float v = j->pepita_viva < 2 && fmodf(a->t, 0.2f) < 0.1f ? 0.35f : 1.0f;
        static const uint32_t BRILHO[5] = { 0xD0FFF0A0, 0xD080E8FF, 0xD0FF7030, 0xD060FFA0, 0xD0C7A7FF };
        spr(S_BRILHO, x - 90, y - 90, 180, 180, alfa(BRILHO[j->mundo], v));
        pepita_mundo(j->mundo, a->t, x - 48, y - 48, 96, v);
        botao(x - 50, y + 46, "Y", 0xFFC99A10, TR("Pegar!", "¡Atrapar!"), 0);
    }
}

static float desc_max;   /* > 0: a descricao encolhe ate caber nessa largura (conquistas com recompensa) */

static void icone_item_mundo(int mundo, int item, float x, float y, float s, float t)
{
    int k = item % 8;
    float cx=x+s*0.5f, cy=y+s*0.5f;
    if (mundo == 3) {
        switch (k) {
        case 0: /* concha */
            spr(S_BOLA,x+9,y+10,38,38,0xFF9AE8F0);
            for(int q=0;q<5;q++) risco(cx,cy+13,cx-15+q*7,y+12,2.2f,0xFF347D9A);
            break;
        case 1: case 4: case 7:
            coral_icone(t,x+5,y+3,s-10,0.94f);
            break;
        case 2: /* estufa de algas */
            caixa(x+10,y+30,36,17,5,0xFF3E8290);
            for(int q=0;q<4;q++) risco(x+15+q*8,y+42,x+12+q*9,y+9,3,0xFF4AD69C);
            break;
        case 3: /* fazenda de algas */
            for(int q=0;q<5;q++) risco(x+9+q*9,y+50,x+5+q*10,y+6+(q%2)*8,3,0xFF38B986);
            break;
        case 5: /* laboratorio marinho */
            caixa(x+11,y+12,34,37,6,0xFF4C8FA8); caixa(x+17,y+18,22,22,5,0xFF9DE7F0);
            ret(x+23,y+4,10,14,0xFFFF8BD4); spr(S_BOLA,x+25,y+23,8,8,0xFFEA78C8);
            break;
        case 6: /* palacio de perolas */
            tri(cx-23,cy+9,cx,cy-22,cx+23,cy+9,0xFF67BFD2);
            for(int q=0;q<3;q++) spr(S_BOLA,x+12+q*13,y+25,10,10,0xFFFFF1D2);
            break;
        }
    } else {
        switch (k) {
        case 0: estrela_icone(t,x+8,y+8,40,1); break;
        case 1: /* telescopio */
            risco(x+13,y+43,x+39,y+16,8,0xFFB6A6E8); risco(x+29,y+26,x+44,y+11,5,0xFFFFE3A0);
            risco(x+27,y+30,x+20,y+49,3,0xFFE1D8FA); break;
        case 2: /* jardim estelar */
            risco(cx,y+49,cx,y+20,3,0xFF64C88B); estrela_icone(t,x+5,y+1,25,1); estrela_icone(t+1,x+27,y+10,23,1); break;
        case 3: /* cometa */
            risco(x+7,y+45,x+40,y+12,8,0xFF9C8AFF); estrela_icone(t,x+27,y+2,25,1); break;
        case 4: /* portal */
            spr(S_BOLA,x+5,y+5,46,46,0xFF5E4A9A); spr(S_BOLA,x+12,y+12,32,32,0xFF18123B); estrela_icone(t,x+18,y+18,20,1); break;
        case 5: /* forja solar */
            for(int q=0;q<8;q++){float a=q*0.7854f;risco(cx+cosf(a)*12,cy+sinf(a)*12,cx+cosf(a)*23,cy+sinf(a)*23,3,0xFFFFD56D);}
            spr(S_BOLA,x+14,y+14,28,28,0xFFFFB74D); spr(S_BOLA,x+20,y+20,16,16,0xFFFFF3B0); break;
        case 6: /* constelacao */
            risco(x+12,y+39,x+27,y+12,2,0xFFBBA8FF); risco(x+27,y+12,x+43,y+36,2,0xFFBBA8FF);
            estrela_icone(t,x+5,y+30,16,1); estrela_icone(t+1,x+20,y+3,17,1); estrela_icone(t+2,x+36,y+28,16,1); break;
        case 7: /* nucleo */
            estrela_icone(t,x+8,y+8,40,1); spr(S_BRILHO,x+1,y+1,54,54,0x60C49AFF); break;
        }
    }
}

static void linha(const App *a, float y, int sel, int icone, const char *nome, const char *desc, int apagado)
{
    int px = 17;
    while (desc_max > 0 && px > 11 && txt_larg(px, desc) > desc_max) px--;
    caixa(614, y, 604, 68, 10, sel ? 0xFFF5B82E : 0x00000000);
    caixa(sel ? 617 : 614, y + (sel ? 3 : 0), sel ? 598 : 604, sel ? 62 : 68, 8, sel ? 0xFF48345A : 0x80322442);
    if (icone >= 0) spr(S_ICONES + icone, 624, y + 6, 56, 56, apagado ? 0xFF50485C : 0xFFFFFFFF);
    txt(694, y + 9, 22, apagado ? 0xFF8A8298 : 0xFFFFFFFF, 0, nome);
    txt(694, y + 39, px, CINZA, 0, desc);
    (void)a;
}

static void preco(float y, double custo, int pode, int mundo)
{
    char n[32];formatar(custo,n,sizeof n);
    uint32_t cor=mundo==4?ASTRO_TXT:mundo==3?CORAL_TXT:mundo==2?LAVA_TXT:mundo==1?CRISTAL_TXT:OURO_TXT;
    txt(1204,y+9,22,pode?cor:0xFFE0605A,2,n);
    if(mundo==4) estrela_icone(0,1204-txt_larg(18,n)-30,y+1,22,1);
    else if(mundo==3) coral_icone(0,1204-txt_larg(18,n)-30,y+1,22,1);
    else if(mundo==2) rocha(0,1204-txt_larg(18,n)-30,y+1,22,1);
    else if(mundo==1) gema(0,1204-txt_larg(18,n)-30,y+1,22,1);
    else spr(S_MOEDA,1204-txt_larg(18,n)-30,y+1,22,22,0xFFFFFFFF);
}

/* preco da compra em quantidade: o total do que o X compraria agora (ou o preco de 1, em vermelho) */
static void preco_lote(const App *a, float y, int mundo, int i)
{
    const Jogo *j = &a->j;
    double c;
    int q = jogo_lote(j, mundo, i, QTD_N[a->qtd], &c);
    if (!q) c = mundo==4?jogo_custo_gera(j,i):mundo==3?jogo_custo_gerw(j,i):mundo==2?jogo_custo_gerl(j,i):mundo==1?jogo_custo_gerc(j,i):jogo_custo_gerador(j,i);
    preco(y + 9, c, q > 0, mundo);
    if (a->qtd && q > 0) {
        char o[16], s[16];
        snprintf(o,sizeof o,"x%d",mundo==4?j->gera[i]:mundo==3?j->gerw[i]:mundo==2?j->gerl[i]:mundo==1?j->gerc[i]:j->ger[i]);
        snprintf(s, sizeof s, "+%d", q);
        txt(1204 - txt_larg(20, o) - 14, y + 38, 20, 0xFF70E070, 2, s);
    }
}

static void cofre(const App *a)
{
    const Jogo *j = &a->j;
    char s[128], n[32];
    sombra(916, 96, 34, OURO_TXT, 1, "COFRE REAL");
    /* banco: as barras de ouro de todos os prestigios se acumulam aqui */
    snprintf(s, sizeof s, TR("No banco: %u barras de ouro  (+%u%% de ouro)", "En el banco: %u lingotes de oro  (+%u%% de oro)"),
             (unsigned)j->barras, (unsigned)j->barras * 5);
    spr(S_ICONES + 21, 700, 128, 28, 28, 0xFFFFFFFF);
    txt(930, 132, 19, OURO_TXT, 1, s);
    if (!jogo_cofre_aberto(j)) {
        spr(S_ICONES + 21, 836, 180, 160, 160, 0xFF50485C);
        txt(916, 370, 24, 0xFFFFFFFF, 1, TR("Trancado", "Cerrado"));
        snprintf(s, sizeof s, TR("Faça %d prestígios para abrir", "Haz %d prestigios para abrirlo"), PRESTIGIOS_COFRE);
        txt(916, 412, 20, CINZA, 1, s);
        snprintf(s, sizeof s, TR("Você tem %u de %d", "Tienes %u de %d"), (unsigned)j->prestigios, PRESTIGIOS_COFRE);
        txt(916, 448, 22, 0xFFE0605A, 1, s);
        return;
    }
    /* pilha das barras: 4, 3, 2 e 1 */
    int k = 0;
    for (int linha = 0; linha < 4; linha++)
        for (int c = 0; c < 4 - linha; c++, k++)
            spr(S_ICONES + 21, 916 - (4 - linha) * 41.0f + c * 82, 270 - linha * 36.0f, 80, 80,
                k < j->macicas ? 0xFFFFFFFF : 0x30FFFFFF);
    snprintf(s, sizeof s, TR("Barras maciças: %d de %d  |  ouro x%u", "Lingotes macizos: %d de %d  |  oro x%u"), j->macicas, NMACICA, 1u << j->macicas);
    txt(916, 364, 20, 0xFFFFFFFF, 1, s);
    snprintf(s, sizeof s, TR("Moeda atual: %s", "Moneda actual: %s"), NOME(MOEDAS[j->macicas]));
    txt(916, 394, 18, CINZA, 1, s);
    if (j->macicas >= NMACICA) {
        moeda(NMACICA, a->t, 846, 440, 140, 1);
        txt(916, 600, 22, OURO_TXT, 1, TR("Cofre completo!", "¡Cofre completo!"));
        return;
    }
    txt(916, 436, 18, CINZA, 1, TR("Próxima moeda", "Siguiente moneda"));
    moeda(j->macicas + 1, a->t, 756, 462, 80, 1);
    txt(852, 474, 26, 0xFFFFFFFF, 0, NOME(MOEDAS[j->macicas + 1]));
    txt(852, 510, 18, CINZA, 0, TR("Dobra todo o ouro para sempre", "Duplica todo el oro para siempre"));
    int pode = j->ouro >= jogo_custo_macica(j);
    caixa(716, 562, 400, 56, 12, pode ? 0xFF5A3C70 : 0xFF322442);
    formatar(jogo_custo_macica(j), n, sizeof n);
    snprintf(s, sizeof s, TR("X: comprar por %s", "X: comprar por %s"), n);
    txt(916, 578, 21, pode ? 0xFFFFFFFF : 0xFFE0605A, 1, s);
}

static void duracao(double s, char *o, int n)
{
    long m = (long)(s / 60);
    if (m >= 1440) snprintf(o, n, TR("%ld d %ld h", "%ld d %ld h"), m / 1440, m % 1440 / 60);
    else if (m >= 60) snprintf(o, n, TR("%ld h %02ld min", "%ld h %02ld min"), m / 60, m % 60);
    else snprintf(o, n, "%ld min", m < 1 ? 1 : m);
}

/* aba Offline: duas melhorias permanentes e quanto rende cada hora fora */
static void offline(const App *a, int sel)
{
    const Jogo *j = &a->j;
    char s[160], n[32];
    sombra(916, 92, 34, OURO_TXT, 1, TR("GANHO OFFLINE", "GANANCIA OFFLINE"));
    snprintf(s, sizeof s, TR("Fora do jogo suas máquinas rendem %d%%, por até %d h", "Fuera del juego tus máquinas rinden %d%%, hasta %d h"),
             jogo_afk_pct(j), jogo_afk_horas(j));
    txt(916, 138, 19, 0xFFFFFFFF, 1, s);
    for (int i = 0; i < 2; i++) {
        float y = 176 + i * 80.0f;
        double c = jogo_afk_custo(j, i);
        if (i == 0) {
            if (c > 0) {
                Jogo t = *j; t.afk_tempo++;
                snprintf(s, sizeof s, TR("Até %d h fora  >  %d h", "Hasta %d h fuera  >  %d h"), jogo_afk_horas(j), jogo_afk_horas(&t));
            } else snprintf(s, sizeof s, TR("Até %d h fora (máximo)", "Hasta %d h fuera (máximo)"), jogo_afk_horas(j));
        } else {
            if (c > 0) {
                Jogo t = *j; t.afk_efic++;
                snprintf(s, sizeof s, TR("Rende %d%% fora  >  %d%%", "Rinde %d%% fuera  >  %d%%"), jogo_afk_pct(j), jogo_afk_pct(&t));
            } else snprintf(s, sizeof s, TR("Rende %d%% fora (máximo)", "Rinde %d%% fuera (máximo)"), jogo_afk_pct(j));
        }
        linha(a, y, i == sel, NGER_ANT + (i ? 9 : 5), i ? TR("Eficiência", "Eficiencia") : TR("Tempo máximo", "Tiempo máximo"), s, 0);
        if (c > 0) preco(y + 22, c, j->ouro >= c, 0);
        else txt(1204, y + 22, 20, 0xFF70E070, 2, TR("MÁXIMO", "MÁXIMO"));
    }
    double o, cr, ma;
    jogo_afk_por_hora(j, &o, &cr, &ma);
    txt(916, 352, 20, 0xFFFFFFFF, 1, TR("A cada hora fora você ganha", "Por cada hora fuera ganas"));
    float y = 392;
    formatar(o, n, sizeof n);
    spr(S_MOEDA, 740, y + 3, 26, 26, 0xFFFFFFFF);
    snprintf(s, sizeof s, TR("%s de ouro", "%s de oro"), n);
    txt(780, y, 24, OURO_TXT, 0, s);
    if (cr > 0) {
        y += 38; formatar(cr, n, sizeof n);
        gema(0, 738, y + 1, 28, 1);
        snprintf(s, sizeof s, TR("%s de cristal", "%s de cristal"), n);
        txt(780, y, 24, CRISTAL_TXT, 0, s);
    }
    if (ma > 0) {
        y += 38; formatar(ma, n, sizeof n); rocha(0,738,y+1,28,1);
        snprintf(s,sizeof s,TR("%s de lava","%s de lava"),n);txt(780,y,24,LAVA_TXT,0,s);
    }
    txt(916, 540, 17, CINZA, 1, TR("Só conta a produção das máquinas (sem cliques nem pepitas).", "Solo cuenta la producción de las máquinas (sin clics ni pepitas)."));
    txt(916, 568, 17, CINZA, 1, TR("As melhorias não somem no prestígio.", "Las mejoras no se pierden con el prestigio."));
    txt(916, 596, 17, CINZA, 1, TR("Mudar a data do console não rende nada.", "Cambiar la fecha de la consola no rinde nada."));
}

/* tela "bem-vindo de volta" */
static void tela_volta(const App *a)
{
    const Retorno *r = &a->ret;
    char s[160], n[32];
    ret(-80, -60, 1440, 840, 0xC8000000);
    caixa(330, 130, 620, 440, 22, 0xFFFFD23C);
    caixa(334, 134, 612, 432, 20, 0xFF221832);
    sombra(640, 156, 40, OURO_TXT, 1, TR("BEM-VINDO DE VOLTA!", "¡BIENVENIDO DE VUELTA!"));
    duracao(r->segundos, n, sizeof n);
    snprintf(s, sizeof s, TR("Você ficou fora por %s", "Estuviste fuera %s"), n);
    txt(640, 212, 24, 0xFFFFFFFF, 1, s);
    float y = 270;
    formatar(r->ouro, n, sizeof n);
    spr(S_MOEDA, 440, y + 2, 34, 34, 0xFFFFFFFF);
    snprintf(s, sizeof s, TR("+%s de ouro", "+%s de oro"), n);
    txt(490, y, 32, OURO_TXT, 0, s);
    if (r->cristal > 0) {
        y += 50; formatar(r->cristal, n, sizeof n);
        gema(0, 436, y, 38, 1);
        snprintf(s, sizeof s, TR("+%s de cristal", "+%s de cristal"), n);
        txt(490, y, 32, CRISTAL_TXT, 0, s);
    }
    if (r->magma > 0) {
        y += 50; formatar(r->magma, n, sizeof n);
        rocha(0, 436, y, 38, 1);
        snprintf(s, sizeof s, TR("+%s de lava", "+%s de lava"), n);
        txt(490, y, 32, LAVA_TXT, 0, s);
    }
    snprintf(s, sizeof s, TR("Suas máquinas renderam %d%% da produção", "Tus máquinas rindieron %d%% de la producción"), jogo_afk_pct(&a->j));
    txt(640, 430, 19, CINZA, 1, s);
    if (r->limitado) {
        snprintf(s, sizeof s, TR("Limite de %d h atingido. Melhore na aba Offline!", "¡Límite de %d h alcanzado! Mejora en la pestaña Offline."), jogo_afk_horas(&a->j));
        txt(640, 460, 19, 0xFFE0A050, 1, s);
    }
    botao(560, 516, "A", 0xFF3C9A3C, TR("Continuar", "Continuar"), 0);
}

/* recompensa de uma conquista, em poucas palavras (cabe na coluna da direita) */
static void conq_recompensa(const Conquista *c, char *s, int n)
{
    switch (c->rec) {
    case RC_CLIQUE:   snprintf(s, n, TR("Clique +%d%%", "Clic +%d%%"), c->val); break;
    case RC_PEPITA:   snprintf(s, n, TR("Pepita +%d%% mais rápida", "Pepita +%d%% más rápida"), c->val); break;
    case RC_PEPITA_T: snprintf(s, n, TR("Pepita fica +%ds", "Pepita dura +%ds"), c->val); break;
    case RC_CRITICO:  snprintf(s, n, TR("Crítico +%d%%", "Crítico +%d%%"), c->val); break;
    case RC_BARATO:   snprintf(s, n, TR("Máquinas -%d%%", "Máquinas -%d%%"), c->val); break;
    case RC_OFFLINE:  snprintf(s, n, TR("Offline +%d%%", "Offline +%d%%"), c->val); break;
    case RC_CALOR:    snprintf(s, n, TR("Calor +%d%%", "Calor +%d%%"), c->val); break;
    case RC_FRENESI:  snprintf(s, n, TR("Frenesi +%ds", "Frenesí +%ds"), c->val); break;
    default: s[0] = 0;
    }
}

/* aba Ascensao: reinicia os tres mundos e da estrelas (+50% em tudo, para sempre). Meta final: Coroa Eterna */
static void ascensao(const App *a)
{
    const Jogo *j = &a->j;
    char s[128], n[32], m[32];
    uint32_t g = jogo_estrelas_ganhas(j);
    int coroa = j->estrelas >= ESTRELAS_FINAL;
    spr(S_BRILHO, 806, 66, 220, 220, coroa ? 0x90FFE060 : 0x60FFC040);
    moeda(NMACICA, a->t, 846, 96, 140, 1);
    sombra(916, 250, 32, OURO_TXT, 1, TR("ASCENSÃO", "ASCENSIÓN"));
    snprintf(s, sizeof s, TR("Estrelas: %u   |   Ascensões: %u", "Estrellas: %u   |   Ascensiones: %u"), (unsigned)j->estrelas, (unsigned)j->ascensoes);
    txt(916, 296, 20, 0xFFFFFFFF, 1, s);
    snprintf(s, sizeof s, TR("Bônus permanente: +%u%% em ouro, cristal e lava", "Bono permanente: +%u%% en oro, cristal y lava"), (unsigned)j->estrelas * 50);
    txt(916, 324, 19, OURO_TXT, 1, s);
    /* meta final */
    if (coroa) txt(916, 360, 21, 0xFF70E070, 1, TR("COROA ETERNA CONQUISTADA!", "¡CORONA ETERNA CONQUISTADA!"));
    else {
        snprintf(s, sizeof s, TR("Coroa Eterna: %u de %d estrelas", "Corona Eterna: %u de %d estrellas"), (unsigned)j->estrelas, ESTRELAS_FINAL);
        txt(916, 360, 19, CINZA, 1, s);
    }
    caixa(716, 388, 400, 14, 7, 0xFF322442);
    {
        float f = (float)j->estrelas / ESTRELAS_FINAL;
        if (f > 1) f = 1;
        if (f > 0.02f) caixa(716, 388, 400 * f, 14, 7, coroa ? 0xFF70E070 : 0xFFF5B82E);
    }
    txt(916, 418, 17, CINZA, 1, TR("Reinicia ouro, cristal e lava (máquinas e poderes).", "Reinicia oro, cristal y lava (máquinas y poderes)."));
    txt(916, 440, 17, CINZA, 1, TR("Mantém conquistas, Cofre, melhorias offline e ranking.", "Conserva logros, Cofre, mejoras offline y ranking."));
    txt(916, 462, 17, CINZA, 1, TR("Depois, o Cofre e o Cristal já abrem desde o começo.", "Después, el Cofre y el Cristal abren desde el inicio."));
    if (g) {
        snprintf(s, sizeof s, TR("Ascendendo agora você ganha: %u estrelas", "Si asciendes ahora ganas: %u estrellas"), (unsigned)g);
        txt(916, 494, 21, 0xFF70E070, 1, s);
    } else {
        formatar(jogo_magma_run(j), n, sizeof n);
        formatar(ASC_MIN, m, sizeof m);
        snprintf(s, sizeof s, TR("Junte %s de lava nesta jornada  (%s)", "Reúne %s de lava en esta jornada  (%s)"), m, n);
        txt(916, 494, 19, 0xFFE0605A, 1, s);
    }
    caixa(716, 524, 400, 56, 12, g ? 0xFF5A3C70 : 0xFF322442);
    if (a->segurar_x > 0) caixa(716, 524, 400 * a->segurar_x / ASC_SEGURAR, 56, 12, 0xFFD98A20);
    if (g) txt(916, 540, 21, 0xFFFFFFFF, 1, TR("Segure X para ascender", "Mantén X para ascender"));
    else txt(916, 540, 21, 0xFF9A90A8, 1, TR("Ainda não dá para ascender", "Aún no puedes ascender"));
}

/* texto que encolhe ate caber na largura dada */
static void txt_cabe(float x, float y, float px, float larg, uint32_t cor, int al, const char *s)
{
    while (px > 11 && txt_larg(px, s) > larg) px--;
    txt(x, y, px, cor, al, s);
}

/* aba Missoes: as 3 missoes do dia, a sequencia de 7 dias e o Bau Diario */
static void missoes(const App *a, int sel)
{
    const Jogo *j = &a->j;
    char s[160], n[32];
    sombra(916, 84, 30, OURO_TXT, 1, TR("MISSÕES DIÁRIAS", "MISIONES DIARIAS"));
    if (!jogo_missoes_ativas(j)) {
        txt(916, 300, 22, 0xFFFFFFFF, 1, TR("Relógio do console indisponível", "Reloj de la consola no disponible"));
        txt_cabe(916, 340, 18, 560, CINZA, 1, TR("As missões voltam quando a data do console estiver certa.", "Las misiones vuelven cuando la fecha de la consola sea correcta."));
        return;
    }
    const int ciclo = jogo_ciclo_hoje(j), aberto = jogo_bau_aberto(j), pronto = jogo_bau_pronto(j);

    /* sequencia: 7 casas; dia 3 muda o premio e dia 7 e o bau especial */
    if (j->seq == 0) snprintf(s, sizeof s, "%s", TR("Abra o baú hoje para começar sua sequência", "Abre el cofre hoy para empezar tu racha"));
    else if (j->seq == 1) snprintf(s, sizeof s, "%s", TR("Sequência: 1 dia seguido", "Racha: 1 día seguido"));
    else snprintf(s, sizeof s, TR("Sequência: %u dias seguidos", "Racha: %u días seguidos"), (unsigned)j->seq);
    txt_cabe(916, 122, 18, 560, 0xFFFFFFFF, 1, s);
    for (int i = 0; i < 7; i++) {
        float x = 716 + i * 58.0f;
        int d = i + 1, feito = d < ciclo || (d == ciclo && aberto), hoje = d == ciclo && !aberto;
        if (hoje) caixa(x - 3, 147, 58, 44, 11, alfa(0xFFF5B82E, 0.65f + 0.35f * sinf(a->t * 5.0f)));
        caixa(x, 150, 52, 38, 9, feito ? 0xFF3E8E4A : 0xFF322442);
        snprintf(n, sizeof n, "%d", d);
        txt(x + 26, 156, 20, feito || hoje ? 0xFFFFFFFF : 0xFF8A8298, 1, n);
        if (d == BAU_BONUS_DIA) txt(x + 26, 192, 13, OURO_TXT, 1, "+25%");
        if (d == BAU_ESPECIAL_DIA) txt(x + 26, 192, 13, OURO_TXT, 1, TR("ESPECIAL", "ESPECIAL"));
    }

    /* as tres missoes */
    for (int i = 0; i < NMISSOES; i++) {
        float y = 214 + i * 68.0f;
        int t;
        double p, mt;
        jogo_missao(j, i, &t, &p, &mt);
        int feita = jogo_missao_feita(j, i);
        caixa(614, y, 604, 62, 10, feita ? 0xA0204A2C : 0x80322442);
        spr(S_ICONES + 20, 624, y + 3, 56, 56, feita ? 0xFFFFFFFF : 0xFFB0A8C0);
        txt(694, y + 6, 21, feita ? 0xFF8FE89A : 0xFFFFFFFF, 0, missao_nome(t));
        caixa(694, y + 38, 380, 14, 7, 0xFF1B1226);
        if (p > 0) caixa(694, y + 38, fmaxf(14.0f, 380.0f * (float)(p / mt)), 14, 7, feita ? 0xFF70E070 : 0xFFF5B82E);
        if (feita) txt(1204, y + 8, 22, 0xFF70E070, 2, TR("FEITA", "HECHA"));
        else {
            if (t == M_TEMPO) snprintf(s, sizeof s, "%d / %d min", (int)(p / 60), (int)(mt / 60));
            else snprintf(s, sizeof s, "%d / %d", (int)p, (int)mt);
            txt(1204, y + 8, 22, 0xFFFFFFFF, 2, s);
        }
    }

    /* o Bau Diario */
    sombra(916, 424, 24, OURO_TXT, 1, TR("BAÚ DIÁRIO", "COFRE DIARIO"));
    if (pronto) {
        Bau b0, b1;
        jogo_bau_previa(j, 0, &b0);
        jogo_bau_previa(j, 1, &b1);
        if (b0.especial) {
            linha(a, 468, 1, 21, TR("BAÚ ESPECIAL!", "¡COFRE ESPECIAL!"),
                  TR("3 barras do Cofre e 2 h de produção", "3 lingotes del Cofre y 2 h de producción"), 0);
        } else {
            formatar(b0.ouro, n, sizeof n);
            snprintf(s, sizeof s, TR("Ouro, cristal e lava das máquinas (+%s de ouro)", "Oro, cristal y lava de las máquinas (+%s de oro)"), n);
            desc_max = 400;
            linha(a, 458, sel == 0, 4, b0.bonus ? TR("37,5 min de produção", "37,5 min de producción") : TR("30 min de produção", "30 min de producción"), s, 0);
            desc_max = 0;
            if (b0.bonus) txt(1204, 480, 22, OURO_TXT, 2, "+25%");
            linha(a, 530, sel == 1, 21, TR("1 barra do Cofre", "1 lingote del Cofre"),
                  TR("+5% de ouro para sempre", "+5% de oro para siempre"), 0);
        }
        txt(916, 628, 17, CINZA, 1, b0.especial ? TR("Aperte X para abrir o baú especial", "Pulsa X para abrir el cofre especial")
                                                  : TR("Cima/baixo escolhe  |  X abre o baú", "Arriba/abajo elige  |  X abre el cofre"));
        return;
    }
    if (aberto) {
        spr(S_ICONES + 21, 650, 462, 100, 100, 0xFFFFFFFF);
        txt(780, 466, 24, 0xFF70E070, 0, TR("Baú aberto hoje!", "¡Cofre abierto hoy!"));
        duracao((double)jogo_dia_restante(j), n, sizeof n);
        snprintf(s, sizeof s, TR("Novas missões em %s", "Nuevas misiones en %s"), n);
        txt_cabe(780, 504, 19, 430, 0xFFFFFFFF, 0, s);
        int nx = (int)(j->seq % BAU_ESPECIAL_DIA) + 1;
        if (nx == BAU_ESPECIAL_DIA) snprintf(s, sizeof s, "%s", TR("Amanhã: baú especial!", "¡Mañana: cofre especial!"));
        else if (nx >= BAU_BONUS_DIA) snprintf(s, sizeof s, TR("Amanhã: dia %d, +25%% de produção", "Mañana: día %d, +25%% de producción"), nx);
        else snprintf(s, sizeof s, "%s", TR("Volte amanhã para manter a sequência", "Vuelve mañana para mantener la racha"));
        txt_cabe(780, 534, 18, 430, OURO_TXT, 0, s);
    } else {
        int feitas = 0;
        for (int i = 0; i < NMISSOES; i++) feitas += jogo_missao_feita(j, i);
        spr(S_ICONES + 21, 650, 462, 100, 100, 0x40FFFFFF);
        snprintf(s, sizeof s, TR("Cumpra as 3 missões para abrir (%d de 3)", "Cumple las 3 misiones para abrir (%d de 3)"), feitas);
        txt_cabe(780, 464, 20, 430, 0xFFFFFFFF, 0, s);
        txt_cabe(780, 496, 18, 430, CINZA, 0, TR("Prêmio: 1 barra do Cofre ou 30 min de produção", "Premio: 1 lingote del Cofre o 30 min de producción"));
        if (ciclo == BAU_ESPECIAL_DIA) snprintf(s, sizeof s, "%s", TR("Hoje é o dia 7: baú especial!", "¡Hoy es el día 7: cofre especial!"));
        else if (ciclo >= BAU_BONUS_DIA) snprintf(s, sizeof s, TR("Dia %d da sequência: +25%% de produção", "Día %d de la racha: +25%% de producción"), ciclo);
        else snprintf(s, sizeof s, "%s", TR("Do 3º dia seguido: +25% de produção", "Desde el 3er día seguido: +25% de producción"));
        txt_cabe(780, 526, 18, 430, OURO_TXT, 0, s);
    }
    txt_cabe(916, 628, 17, 580, CINZA, 1, TR("As missões valem só no dia. Faltar um dia zera a sequência.", "Las misiones valen solo ese día. Faltar un día reinicia la racha."));
}

static void painel(const App *a)
{
    const Jogo *j = &a->j;
    static const char *const abas_pt[NABAS] = { "Garimpo", "Poderes", "Conquistas", "Prestígio", "Offline", "Cofre", "Ascensão", "Missões" };
    static const char *const abas_es[NABAS] = { "Minería", "Poderes", "Logros", "Prestigio", "Offline", "Cofre", "Ascensión", "Misiones" };
    const char *abas[NABAS];
    for (int i = 0; i < NABAS; i++) abas[i] = g_idioma ? abas_es[i] : abas_pt[i];
    if (j->mundo == 1) abas[ABA_GARIMPO] = TR("Cristais", "Cristales");
    if (j->mundo == 2) abas[ABA_GARIMPO] = TR("Lava", "Lava");
    if (j->mundo == 3) abas[ABA_GARIMPO] = TR("Corais", "Corales");
    if (j->mundo == 4) abas[ABA_GARIMPO] = TR("Estrelas", "Estrellas");
    char s[128], n[32];
    caixa(600, 24, 632, 636, 16, 0xD0160F20);
    for (int i = 0; i < NABAS; i++) {
        const float tx = 606 + i * 78.0f;   /* 8 abas: 74 de largura, 4 de folga */
        caixa(tx, 36, 74, 40, 10, i == a->aba ? (j->mundo && i == ABA_GARIMPO ? (j->mundo == 2 ? 0xFFFF7A3C : j->mundo==3 ? 0xFF36CFE0 : j->mundo==4 ? 0xFFB58AFF : 0xFF60E0FF) : 0xFFF5B82E) : 0xFF322442);
        float fpx = 15;   /* a maior letra que cabe na aba */
        while (fpx > 10 && txt_larg(fpx, abas[i]) > 70) fpx--;
        txt(tx + 37, 50, fpx, i == a->aba ? 0xFF2A1800 : 0xFFD8D0E4, 1, abas[i]);
        if (i == ABA_MISSOES && jogo_bau_pronto(j)) {   /* bolinha pulsando: tem baú para abrir */
            float k = 0.5f + 0.5f * sinf(a->t * 6.0f);
            caixa(tx + 56, 29, 20, 20, 10, 0xFFFFFFFF);
            caixa(tx + 59, 32, 14, 14, 7, alfa(0xFFE0302A, 0.6f + 0.4f * k));
        }
    }
    mundo_atual = j->mundo;
    int n_lin = linhas(a->aba), r = a->rolagem[a->aba], sel = a->sel[a->aba];
    if (sel >= n_lin) sel = r = 0;
    if (a->aba == ABA_COFRE) {
        cofre(a);
    } else if (a->aba == ABA_ASCENSAO) {
        ascensao(a);
    } else if (a->aba == ABA_MISSOES) {
        missoes(a, sel);
    } else if (a->aba == ABA_OFFLINE) {
        offline(a, sel);
    } else if (a->aba != ABA_PRESTIGIO) {
        for (int k = 0; k < VISIVEIS && r + k < n_lin; k++) {
            int i = r + k;
            float y = 88 + k * 76.0f;
            if (a->aba == ABA_GARIMPO && j->mundo == 4) {
                int oculto=i>0&&!j->gera[i-1]&&!j->gera[i]&&j->astros_total<GERA[i].custo*0.5;
                formatar(GERA[i].producao,n,sizeof n);
                if (GERA[i].producao < 1) { snprintf(n, sizeof n, "%.2g", GERA[i].producao); if (n[1] == '.') n[1] = ','; };
                snprintf(s,sizeof s,TR("+%s/s cada  -  %s","+%s/s c/u  -  %s"),n,DESC(GERA[i]));
                if(txt_larg(17,s)>380)snprintf(s,sizeof s,TR("+%s/s cada","+%s/s c/u"),n);
                linha(a,y,i==sel,-1,oculto?"???":NOME(GERA[i]),oculto?TR("Continue brilhando","Sigue brillando"):s,oculto); if(i<NGER_ANT) icone_item_mundo(4,i,624,y+6,56,a->t); else spr(S_ICONES+58+(i-NGER_ANT),624,y+6,56,56,oculto?0xFF50485C:0xFFFFFFFF);
                snprintf(s,sizeof s,"x%d",j->gera[i]);txt(1204,y+38,20,0xFFFFFFFF,2,s);preco_lote(a,y,4,i);
            } else if (a->aba == ABA_PODERES && i >= (j->mundo ? NPODC : NPOD)) {
                int w = j->mundo, x = i - (w ? NPODC : NPOD);
                double saldo = w == 4 ? j->astros : w == 3 ? j->corais : w == 2 ? j->magma : w ? j->cristal : j->ouro;
                linha(a, y, i == sel, -1, NOME(PODX[w][x]), DESC(PODX[w][x]), 0);
                if (w >= 3) icone_item_mundo(w, x, 624, y + 6, 56, a->t);
                else caixa(634, y + 16, 36, 36, 18, w == 2 ? 0xFFFF7030 : w ? 0xFF60D0FF : 0xFFFFC818);
                if (j->podx[w] >> x & 1) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, PODX[w][x].custo, saldo >= PODX[w][x].custo, w);
            } else if (a->aba == ABA_PODERES && j->mundo == 4) {
                linha(a,y,i==sel,-1,NOME(PODA[i]),DESC(PODA[i]),0); icone_item_mundo(4,i,624,y+6,56,a->t);
                if(j->poda[i])txt(1204,y+22,20,0xFF70E070,2,TR("ATIVO","ACTIVO"));else preco(y+9,PODA[i].custo,j->astros>=PODA[i].custo,4);
            } else if (a->aba == ABA_GARIMPO && j->mundo == 3) {
                int oculto=i>0&&!j->gerw[i-1]&&!j->gerw[i]&&j->corais_total<GERW[i].custo*0.5;
                formatar(GERW[i].producao,n,sizeof n);
                if (GERW[i].producao < 1) { snprintf(n, sizeof n, "%.2g", GERW[i].producao); if (n[1] == '.') n[1] = ','; }
                snprintf(s,sizeof s,TR("+%s/s cada  -  %s","+%s/s c/u  -  %s"),n,DESC(GERW[i]));
                if(txt_larg(17,s)>380)snprintf(s,sizeof s,TR("+%s/s cada","+%s/s c/u"),n);
                linha(a,y,i==sel,-1,oculto?"???":NOME(GERW[i]),oculto?TR("Continue cultivando","Sigue cultivando"):s,oculto); if(i<NGER_ANT) icone_item_mundo(3,i,624,y+6,56,a->t); else spr(S_ICONES+56+(i-NGER_ANT),624,y+6,56,56,oculto?0xFF50485C:0xFFFFFFFF);
                snprintf(s,sizeof s,"x%d",j->gerw[i]);txt(1204,y+38,20,0xFFFFFFFF,2,s);preco_lote(a,y,3,i);
            } else if (a->aba == ABA_GARIMPO && j->mundo == 2) {
                int oculto = i > 0 && !j->gerl[i - 1] && !j->gerl[i] && jogo_magma_run(j) < GERL[i].custo * 0.5;
                formatar(GERL[i].producao, n, sizeof n);
                if (GERL[i].producao < 1) { snprintf(n, sizeof n, "%.2g", GERL[i].producao); if (n[1] == '.') n[1] = ','; };
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GERL[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, (i < NGER_ANT ? 36 + i : 54 + (i - NGER_ANT)), oculto ? "???" : NOME(GERL[i]), oculto ? TR("Continue derretendo", "Sigue fundiendo") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->gerl[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 2, i);
            } else if (a->aba == ABA_GARIMPO && j->mundo) {
                int oculto = i > 0 && !j->gerc[i - 1] && !j->gerc[i] && jogo_cristal_run(j) < GERC[i].custo * 0.5;
                formatar(GERC[i].producao, n, sizeof n);
                if (GERC[i].producao < 1) { snprintf(n, sizeof n, "%.2g", GERC[i].producao); if (n[1] == '.') n[1] = ','; };
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GERC[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, (i < NGER_ANT ? 22 + i : 52 + (i - NGER_ANT)), oculto ? "???" : NOME(GERC[i]), oculto ? TR("Continue lapidando", "Sigue tallando") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->gerc[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 1, i);
            } else if (a->aba == ABA_GARIMPO) {
                /* so aparece o nome depois que o anterior foi comprado */
                int oculto = i > 0 && !j->ger[i - 1] && !j->ger[i] && j->total_run < GER[i].custo * 0.5;
                formatar(GER[i].producao, n, sizeof n);
                if (GER[i].producao < 1) { snprintf(n, sizeof n, "%.2g", GER[i].producao); if (n[1] == '.') n[1] = ','; };
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GER[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, i < NGER_ANT ? i : 50 + (i - NGER_ANT), oculto ? "???" : NOME(GER[i]), oculto ? TR("Continue garimpando", "Sigue minando") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->ger[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 0, i);
            } else if (a->aba == ABA_PODERES && j->mundo == 3) {
                linha(a,y,i==sel,-1,NOME(PODW[i]),DESC(PODW[i]),0); icone_item_mundo(3,i+8,624,y+6,56,a->t);
                if(j->podw[i])txt(1204,y+22,20,0xFF70E070,2,TR("ATIVO","ACTIVO"));else preco(y+9,PODW[i].custo,j->corais>=PODW[i].custo,3);
            } else if (a->aba == ABA_PODERES && j->mundo == 2) {
                linha(a, y, i == sel, 44 + i, NOME(PODL[i]), DESC(PODL[i]), 0);
                if (j->podl[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, PODL[i].custo, j->magma >= PODL[i].custo, 2);
            } else if (a->aba == ABA_PODERES && j->mundo) {
                linha(a, y, i == sel, 30 + i, NOME(PODC[i]), DESC(PODC[i]), 0);
                if (j->podc[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, PODC[i].custo, j->cristal >= PODC[i].custo, 1);
            } else if (a->aba == ABA_PODERES) {
                linha(a, y, i == sel, NGER_ANT + i, NOME(POD[i]), DESC(POD[i]), 0);
                if (j->pod[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, POD[i].custo, j->ouro >= POD[i].custo, 0);
            } else {
                desc_max = CONQ[i].rec ? 330 : 0;
                linha(a, y, i == sel, 20, NOME(CONQ[i]), DESC(CONQ[i]), !j->conq[i]);
                desc_max = 0;
                {
                    char rc[40];
                    uint32_t cor = j->conq[i] ? 0xFF70E070 : 0xFF706880;
                    snprintf(rc, sizeof rc, "+%d%%", CONQ[i].pts);
                    txt(1204, y + (CONQ[i].rec ? 10 : 22), 20, cor, 2, rc);
                    if (CONQ[i].rec) {
                        conq_recompensa(&CONQ[i], rc, sizeof rc);
                        txt(1204, y + 40, txt_larg(15, rc) > 150 ? 13 : 15, j->conq[i] ? 0xFFFFD23C : 0xFF8A7F40, 2, rc);
                    }
                }
            }
        }
        if (n_lin > VISIVEIS) {           /* barra de rolagem */
            ret(1222, 88, 4, 524, 0x40FFFFFF);
            ret(1222, 88 + 524.0f * r / n_lin, 4, 524.0f * VISIVEIS / n_lin, 0xFFF5B82E);
        }
        if (a->aba == ABA_CONQUISTAS) {
            snprintf(s, sizeof s, TR("%d de %d  |  +%d%% em tudo  |  %s", "%d de %d  |  +%d%% en todo  |  %s"),
                     jogo_conq_qtd(j), NCONQ, jogo_conq_pts(j), jogo_titulo(j));
        } else if (a->aba == ABA_GARIMPO && j->mundo == 4) {
            snprintf(s,sizeof s,TR("Órbita x%.2f  |  máquinas: x3 em 10, x9 em 25, x27 em 50","Órbita x%.2f  |  máquinas: x3 en 10, x9 en 25, x27 en 50"),jogo_bonus_orbita(j));
        } else if (a->aba == ABA_GARIMPO && j->mundo == 3) {
        } else if (a->aba == ABA_GARIMPO && j->mundo == 3) {
            snprintf(s,sizeof s,TR("Diversidade x%.2f  |  dobra em 25/50/100/200","Diversidad x%.2f  |  se duplica en 25/50/100/200"),jogo_bonus_recife(j));
        } else if (a->aba == ABA_GARIMPO && j->mundo == 2) {
            snprintf(s, sizeof s, TR("Calor: x%.2f na lava  |  Bônus no cristal: x%.2f", "Calor: x%.2f en la lava  |  Bono al cristal: x%.2f"), jogo_bonus_calor(j), jogo_bonus_lava(j));
        } else if (a->aba == ABA_GARIMPO && j->mundo) {
            snprintf(s, sizeof s, TR("Cadeia: +0,5%% por máquina do nível abaixo  |  Ouro x%.2f", "Cadena: +0,5%% por máquina del nivel inferior  |  Oro x%.2f"), jogo_bonus_cristal(j));
            if (!jogo_lava_aberto(j) && fmodf(a->t, 8.0f) < 4.0f) {   /* alterna com a explicacao da cadeia */
                char m[32];
                formatar(jogo_cristal_run(j), n, sizeof n);
                formatar(LAVA_ABRE, m, sizeof m);
                snprintf(s, sizeof s, TR("Vulcão: %d%%  (%s de %s de cristal)", "Volcán: %d%%  (%s de %s de cristal)"), (int)(100 * jogo_cristal_run(j) / LAVA_ABRE), n, m);
            }
        } else if (a->aba == ABA_GARIMPO)
            snprintf(s, sizeof s, "%s", TR("Com 25, 50, 100 e 200 unidades a produção dobra", "Con 25, 50, 100 y 200 unidades la producción se duplica"));
        else if (j->mundo == 4)
            snprintf(s,sizeof s,"%s",TR("Poderes celestiais iluminam sua constelação","Los poderes celestiales iluminan tu constelación"));
        else if (j->mundo == 3)
            snprintf(s,sizeof s,"%s",TR("Poderes aquáticos fortalecem seus recifes","Los poderes acuáticos fortalecen tus arrecifes"));
        else if (j->mundo == 2)
            snprintf(s, sizeof s, "%s", TR("Clique na lava para encher a erupção", "Haz clic en la lava para llenar la erupción"));
        else if (j->mundo)
            snprintf(s, sizeof s, "%s", TR("Poderes de cristal não somem no prestígio", "Los poderes de cristal no se pierden con el prestigio"));
        else
            snprintf(s, sizeof s, "%s", TR("Cada poder é comprado uma vez", "Cada poder se compra una sola vez"));
        txt(916, 628, 17, CINZA, 1, s);
    } else {
        uint32_t g = jogo_barras_ganhas(j);
        spr(S_BRILHO, 806, 70, 220, 220, 0x70FFD040);
        spr(S_ICONES + 21, 846, 110, 140, 140, 0xFFFFFFFF);
        snprintf(s, sizeof s, TR("Barras de ouro: %u", "Lingotes de oro: %u"), (unsigned)j->barras);
        sombra(916, 270, 34, OURO_TXT, 1, s);
        snprintf(s, sizeof s, TR("Bônus permanente: +%u%% em todo o ouro", "Bono permanente: +%u%% en todo el oro"), (unsigned)j->barras * 5);
        txt(916, 316, 20, 0xFFFFFFFF, 1, s);
        txt(916, 370, 18, CINZA, 1, TR("Recomece do zero e ganhe barras de ouro.", "Empieza de cero y gana lingotes de oro."));
        txt(916, 396, 18, CINZA, 1, TR("Cada barra dá +5% para sempre.", "Cada lingote da +5% para siempre."));
        txt(916, 422, 18, CINZA, 1, TR("Conquistas e estatísticas são mantidas.", "Logros y estadísticas se conservan."));
        snprintf(s, sizeof s, TR("Reiniciando agora você ganha: %u", "Si reinicias ahora ganas: %u"), (unsigned)g);
        txt(916, 474, 22, g ? 0xFF70E070 : 0xFFE0605A, 1, s);
        caixa(716, 524, 400, 56, 12, g ? 0xFF5A3C70 : 0xFF322442);
        if (a->segurar_x > 0) caixa(716, 524, 400 * a->segurar_x / 2.0f, 56, 12, 0xFFD98A20);
        if (g) txt(916, 540, 21, 0xFFFFFFFF, 1, TR("Segure X para fazer prestígio", "Mantén X para hacer prestigio"));
        else {
            formatar(1e8, n, sizeof n);
            snprintf(s, sizeof s, TR("Junte %s de ouro para liberar", "Junta %s de oro para desbloquear"), n);
            txt(916, 541, 19, CINZA, 1, s);
        }
    }
}

/* Mapa dos cinco mundos. A arte base ja traz o pergaminho e as cinco medalhas. */
static void tela_mapa(const App *a)
{
    const Jogo *j=&a->j;
    static const float cx[5]={142,390,636,888,1141};
    int aberto[5];
    char l1[96],l2[160],n1[32],n2[32];
    for(int i=0;i<5;i++)aberto[i]=jogo_mundo_aberto(j,i);
    spr(S_MAPA_FUNDO,0,0,1280,720,0xFFFFFFFF);
    txt(642,34,30,0x70FFE8B0,1,TR("MAPA DOS MUNDOS","MAPA DE MUNDOS"));
    txt(640,32,30,0xFF3A1E08,1,TR("MAPA DOS MUNDOS","MAPA DE MUNDOS"));
    /* Escurece emblema e placa dos mundos ainda bloqueados. */
    for(int i=1;i<5;i++) if(!aberto[i] && i<4) {
        /* Escurece a medalha em formato circular, sem criar blocos quadrados no pergaminho. */
        spr(S_BOLA,cx[i]-112,225,224,224,0xB8000710);
        ret(cx[i]-116,438,232,88,0x9A090710);
        caixa(cx[i]-105,454,210,58,10,0xFF1B1525);
        txt(cx[i],475,27,0xFFD0CCD8,1,"????");
    }
    /* O quinto mundo comeca cinza ("????", ja na arte base) e, ao liberar, a medalha do Mundo Celestial
       (arte/mapa_astro.png, feita por montar_astro.py) cobre a cinza. Ela e um recorte opaco da arte 1672x941. */
    if(aberto[4]) {
        const float k=1280.0f/1672.0f;
        float pulso=0.30f+0.18f*sinf(a->t*2.2f);
        spr(S_BRILHO,1141-130,337-130,260,260,alfa(0xFFB58AFF,pulso));
        spr(S_MAPA_ASTRO,1322*k,276*k,350*k,420*k,0xFFFFFFFF);
        /* brilhos que piscam sobre o ceu da medalha */
        static const float E[5][3]={{-55,-62,0.0f},{48,-48,1.3f},{-30,-12,2.1f},{62,6,0.7f},{8,-78,1.9f}};
        for(int i=0;i<5;i++){
            float b=0.5f+0.5f*sinf(a->t*3.0f+E[i][2]*3.0f);
            float r=(3.5f+4.5f*b);
            ret(1141+E[i][0]-r,337+E[i][1]-0.8f,2*r,1.6f,alfa(0xFFFFF4C8,0.35f+0.6f*b));
            ret(1141+E[i][0]-0.8f,337+E[i][1]-r,1.6f,2*r,alfa(0xFFFFF4C8,0.35f+0.6f*b));
        }
    }
    /* realce da selecao */
    if(a->mapa_sel>=0 && a->mapa_sel<5) {
        float x=cx[a->mapa_sel], w=aberto[a->mapa_sel]?170:140;
        spr(S_BRILHO,x-w/2,280,w,w,alfa(a->mapa_sel==4?0xFFB58AFF:a->mapa_sel==3?0xFF45DDF0:0xFFFFD050,0.25f+0.16f*sinf(a->t*4)));
        ret(x-3,220,6,8,0xFFFFE7A0);
    }
    int m=a->mapa_sel,livre=aberto[m];
    if(livre) {
        static const char *const pt[5]={"MUNDO 1 - MOEDA","MUNDO 2 - CRYSTAL","MUNDO 3 - LAVA","MUNDO 4 - AQUATICO","MUNDO 5 - CELESTIAL"};
        static const char *const es[5]={"MUNDO 1 - MONEDA","MUNDO 2 - CRISTAL","MUNDO 3 - LAVA","MUNDO 4 - ACUATICO","MUNDO 5 - CELESTIAL"};
        snprintf(l1,sizeof l1,"%s",TR(pt[m],es[m]));
        snprintf(l2,sizeof l2,"%s",m==j->mundo?TR("Voce esta aqui","Estas aqui"):TR("Aperte A para ir ate este mundo","Pulsa A para ir a este mundo"));
    } else {
        if(m==1) {
            unsigned tem=j->prestigios>PRESTIGIOS_COFRE?PRESTIGIOS_COFRE:j->prestigios;
            snprintf(l1,sizeof l1,TR("MUNDO 2 TRANCADO","MUNDO 2 CERRADO"));
            snprintf(l2,sizeof l2,TR("Faça %d prestigios para liberar (%u/%d)","Haz %d prestigios para desbloquear (%u/%d)"),PRESTIGIOS_COFRE,tem,PRESTIGIOS_COFRE);
        } else if(m==2) {
            formatar(jogo_cristal_run(j),n1,sizeof n1);formatar(LAVA_ABRE,n2,sizeof n2);
            snprintf(l1,sizeof l1,TR("MUNDO 3 TRANCADO","MUNDO 3 CERRADO"));
            snprintf(l2,sizeof l2,TR("Junte %s de cristal nesta jornada (%s/%s)","Reune %s de cristal en esta jornada (%s/%s)"),n2,n1,n2);
        } else if(m==3) {
            formatar(j->magma_total,n1,sizeof n1);formatar(AQUA_ABRE,n2,sizeof n2);
            snprintf(l1,sizeof l1,TR("MUNDO 4 TRANCADO","MUNDO 4 CERRADO"));
            snprintf(l2,sizeof l2,TR("Acumule %s de lava (%s/%s)","Acumula %s de lava (%s/%s)"),n2,n1,n2);
        } else {
            formatar(j->corais_total,n1,sizeof n1);formatar(ASTRO_ABRE,n2,sizeof n2);
            snprintf(l1,sizeof l1,TR("MUNDO 5 TRANCADO","MUNDO 5 CERRADO"));
            snprintf(l2,sizeof l2,TR("Cultive %s de corais no total (%s/%s)","Cultiva %s de corales en total (%s/%s)"),n2,n1,n2);
        }
    }
    caixa(170,546,940,66,18,0xE02A1808);caixa(174,550,932,58,15,0xFF3A2410);
    txt(640,553,25,livre?0xFFFFD23C:0xFFFF8A70,1,l1);txt(640,582,19,0xFFF4E8D0,1,l2);
    caixa(300,622,680,40,14,0xD02A1808);float x=322;
    botao(x,628,"< >",0xFF6A6478,TR("Escolher","Elegir"),&x);
    botao(x,628,"A",0xFF3C9A3C,TR("Ir para o mundo","Ir al mundo"),&x);
    botao(x,628,"B",0xFF6A6478,TR("Fechar","Cerrar"),&x);
}

/* texto branco com contorno escuro, como na arte do menu de pausa */
static void txt_contorno(float x, float y, float px, uint32_t cor, int al, const char *s)
{
    static const float D[5][2] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 }, { 1.5f, 3 } };
    for (int k = 0; k < 5; k++) txt(x + D[k][0], y + D[k][1], px, 0xFF3A1E00, al, s);
    txt(x, y, px, cor, al, s);
}

/* encolhe o texto ate caber na largura (o espanhol e mais comprido) */
static float cabe(float px, float larg, const char *s)
{
    float w = txt_larg(px, s);
    return w > larg ? px * larg / w : px;
}

/* menu de pausa: a arte vem de arte/pausa_original.png (cortada por montar_pausa.py);
   o jogo escreve os textos por cima, entao idioma, ligado/desligado e estatisticas mudam sozinhos */
#define PZ_K 0.50f                      /* escala da arte (largura 1205 -> tela 1280 x 720) */
#define PZ_X(ax) (338.75f + (ax) * PZ_K) /* x da tela para um x da arte */
#define PZ_Y(ay) (17.0f + (ay) * PZ_K)   /* y da tela para um y da arte */

static void tela_pausa(const App *a)
{
    enum { NL = 9, EX = 83 };            /* EX: o que a linha do ranking empurra para baixo (em px da arte) */
    static const int TOPO[NL] = { 310, 407, 494, 578, 662, 743, 827, 908, 991 };   /* inicio de cada linha na arte */
    static const int ICO[NL] = { 0, 1, 2, 3, 4, 5, 8, 6, 7 };                       /* icone de cada linha */
    const Jogo *j = &a->j;
    char n[32];
    float pulso = 0.5f + 0.5f * sinf(a->t * 4);
    ret(-80, -60, 1440, 840, 0xC0000000);
    spr(S_MAPA_PAUSA_TOPO, PZ_X(100), PZ_Y(0), 502, 156, 0xFFFFFFFF);
    const char *op[NL] = {
        TR("Continuar", "Continuar"),
        TR("Salvar agora", "Guardar ahora"),
        j->efeitos ? TR("Sons: ligados", "Sonido: activado") : TR("Sons: desligados", "Sonido: desactivado"),
        j->musica ? TR("Música: ligada", "Música: activada") : TR("Música: desligada", "Música: desactivada"),
        j->vibracao ? TR("Vibração: ligada", "Vibración: activada") : TR("Vibração: desligada", "Vibración: desactivada"),
        TR("Mapa dos mundos", "Mapa de mundos"),
        TR("Ranking", "Ranking"),
        TR("Idioma: Português", "Idioma: Español"),
        TR("Salvar e ir ao lobby", "Guardar e ir al lobby") };
    for (int i = 0; i < NL; i++) {
        int sel = i == a->pausa_sel;
        float y = PZ_Y(TOPO[i] - (sel ? 4 : 2));
        if (sel) spr(S_BRILHO, PZ_X(205) - 18, y - 26, 398 + 36, 52 + 52, alfa(0xFFFFC040, 0.22f + 0.22f * pulso));
        spr(sel ? S_MAPA_PAUSA_LINHA_SEL : S_MAPA_PAUSA_LINHA, PZ_X(205), y, 398, sel ? 52 : 45, 0xFFFFFFFF);
        float cy = PZ_Y(TOPO[i] + (i == 0 ? 50 : 43));
        spr(S_MAPA_PAUSA_I0 + ICO[i], PZ_X(280), PZ_Y(TOPO[i] - 2), 75, 50, 0xFFFFFFFF);
        float px = cabe(22, 262, op[i]), tw = txt_larg(px, op[i]), cx = PZ_X(650);
        if (cx - tw / 2 < PZ_X(425)) cx = PZ_X(425) + tw / 2;         /* nao encosta no icone */
        if (cx + tw / 2 > PZ_X(965)) cx = PZ_X(965) - tw / 2;
        txt_contorno(cx, cy - px * 0.62f, px, 0xFFFFFFFF, 1, op[i]);
    }
    spr(S_MAPA_PAUSA_PAINEL, PZ_X(205), PZ_Y(990 + EX), 398, 96, 0xFFFFFFFF);
    const uint32_t AMARELO = 0xFFFFE23A;
    char v[4][32];
    formatar(j->total_geral, v[0], sizeof v[0]);
    formatar(j->cliques, v[1], sizeof v[1]);
    snprintf(v[2], sizeof v[2], "%d", (int)j->pepitas);
    snprintf(v[3], sizeof v[3], "%u", (unsigned)j->prestigios);
    int seg = (int)j->segundos;
    snprintf(n, sizeof n, "%dh %02dmin", seg / 3600, seg / 60 % 60);
    const char *rot[4] = { TR("Ouro total: ", "Oro total: "), TR("Cliques: ", "Clics: "), TR("Pepitas: ", "Pepitas: "), TR("Tempo de jogo: ", "Tiempo de juego: ") };
    const char *r2 = TR("   Prestígios: ", "   Prestigios: ");
    const float PX0 = PZ_X(507), PLARG = 214.0f;
    float py[4] = { PZ_Y(1033 + EX), PZ_Y(1070 + EX), PZ_Y(1107 + EX), PZ_Y(1143 + EX) };
    for (int k = 0; k < 4; k++) {
        const char *val = k == 3 ? n : v[k];
        float px = 16;
        float w = txt_larg(px, rot[k]) + txt_larg(px, val);
        if (k == 2) w += txt_larg(px, r2) + txt_larg(px, v[3]);
        if (w > PLARG) px *= PLARG / w;
        float x = PX0, y = py[k] - px * 0.62f;
        txt_contorno(x, y, px, 0xFFFFFFFF, 0, rot[k]); x += txt_larg(px, rot[k]);
        txt_contorno(x, y, px, AMARELO, 0, val); x += txt_larg(px, val);
        if (k == 2) {
            txt_contorno(x, y, px, 0xFFFFFFFF, 0, r2); x += txt_larg(px, r2);
            txt_contorno(x, y, px, AMARELO, 0, v[3]);
        }
    }
    spr(S_MAPA_PAUSA_BARRA, PZ_X(250), PZ_Y(1178 + EX), 352, 56, 0xFFFFFFFF);
    txt_contorno(PZ_X(418), PZ_Y(1230 + EX) - 11, 19, 0xFFFFFFFF, 0, TR("Escolher", "Elegir"));
    txt_contorno(PZ_X(762), PZ_Y(1230 + EX) - 11, 19, 0xFFFFFFFF, 0, TR("Voltar", "Volver"));
}

/* risco fino entre dois pontos */
static void risco(float x0, float y0, float x1, float y1, float esp, uint32_t cor)
{
    float dx = x1 - x0, dy = y1 - y0, c = sqrtf(dx * dx + dy * dy);
    if (c < 0.5f) return;
    float nx = -dy / c * esp / 2, ny = dx / c * esp / 2;
    const float p[4][2] = { { x0 + nx, y0 + ny }, { x1 + nx, y1 + ny }, { x0 - nx, y0 - ny }, { x1 - nx, y1 - ny } };
    const Sprite *b = &SPR[S_BRANCO];
    gfx_quad(p, (b->x + 3.0f) / ATLAS_W, (b->y + 3.0f) / ATLAS_H,
             (b->x + 5.0f) / ATLAS_W, (b->y + 5.0f) / ATLAS_H, cor);
}

/* rachaduras que crescem do centro conforme k vai de 0 a 1 */
static void rachaduras(float cx, float cy, float raio, float k)
{
    for (int r = 0; r < 7; r++) {
        float ang = r * 0.8976f + 0.35f, x = cx, y = cy;
        float ate = (k - r * 0.04f) * 5.0f;
        for (int s = 0; s < 4 && ate > s; s++) {
            float a = ang + ((r + s) % 2 ? 0.45f : -0.45f);
            float c = raio * 0.23f * (ate - s < 1 ? ate - s : 1);
            float nx = x + cosf(a) * c, ny = y + sinf(a) * c;
            float esp = 9.0f - s * 1.8f;
            risco(x, y, nx, ny, esp + 4, 0xFF6E4208);
            risco(x, y, nx, ny, esp * 0.45f, 0xFFFFFBE0);
            x = nx; y = ny;
        }
    }
}

/* moldura hexagonal (pontas laterais) usada na tela de creditos: fundo preto + contorno dourado */
static void hexa(float cx, float cy, float w, float h, float corte, uint32_t fundo, uint32_t borda, float esp)
{
    float px[6] = { cx - w / 2, cx - w / 2 + corte, cx + w / 2 - corte, cx + w / 2, cx + w / 2 - corte, cx - w / 2 + corte };
    float py[6] = { cy, cy - h / 2, cy - h / 2, cy, cy + h / 2, cy + h / 2 };
    for (int i = 0; i < 6; i++) tri(cx, cy, px[i], py[i], px[(i + 1) % 6], py[(i + 1) % 6], fundo);
    for (int i = 0; i < 6; i++) {
        int j = (i + 1) % 6;
        risco(px[i], py[i], px[j], py[j], esp, borda);
    }
}

/* fundo dos creditos: preto, faixas cinza e faixas douradas nos cantos opostos */
static void fundo_creditos(float al)
{
    ret(-80, -60, 1440, 840, alfa(0xFF050505, al));
    risco(1000, -60, 1500, 440, 120, alfa(0xFF141414, al));
    risco(1180, -60, 1500, 260, 70, alfa(0xFF101010, al));
    risco(-100, 660, 340, 1100, 120, alfa(0xFF131313, al));
    const uint32_t ouro = 0xFFD9A21B, escuro = 0xFF8A5E0C;
    /* canto superior esquerdo */
    risco(-60, 300, 300, -60, 70, alfa(escuro, al));
    risco(-50, 250, 250, -50, 62, alfa(ouro, al));
    risco(40, 200, 310, -70, 10, alfa(0xFFF0C040, al));
    risco(-30, 380, 110, 240, 6, alfa(ouro, al));
    /* canto inferior direito */
    risco(1340, 420, 980, 780, 70, alfa(escuro, al));
    risco(1330, 470, 1030, 770, 62, alfa(ouro, al));
    risco(1240, 520, 970, 790, 10, alfa(0xFFF0C040, al));
    risco(1320, 340, 1170, 490, 6, alfa(ouro, al));
}

static void tela_creditos(const App *a)
{
    float t = INTRO_DUR - a->intro_t;
    float sai = a->intro_t < 0.5f ? a->intro_t / 0.5f : 1;
    float entra = t < 0.4f ? t / 0.4f : 1;

    if (!a->estourou) {
        float k = (t - 0.6f) / (INTRO_ESTOURO - 0.6f);
        if (k < 0) k = 0;
        float lado = (300 + 110 * k * k) * (1 - 0.09f * a->aperto);
        float x = 640 + sinf(a->t * 95) * 14 * k * k, y = 320 + cosf(a->t * 77) * 10 * k * k;
        spr(S_BRILHO, x - lado, y - lado, lado * 2, lado * 2, alfa(0x50FFB428, entra * (1 + k)));
        spr_rot(S_RAIOS, x, y, 560, a->t * (0.2f + k), alfa(0x30FFD860, entra));
        uint32_t cor = 0xFF000000 | 0xFF0000 | (uint32_t)(255 - 70 * k * k) << 8 | (uint32_t)(255 - 120 * k * k);
        spr(S_MOEDA, x - lado / 2, y - lado / 2, lado, lado, alfa(cor, entra));
        rachaduras(x, y, lado / 2, (k - 0.4f) / 0.6f);
        float recuo = 34 * (1 - a->aperto);         /* a mao bate e volta */
        spr(S_MAO, x + 20 + recuo, y + 30 + recuo, 150, 150, alfa(0xFFFFFFFF, entra));
        sombra(640, 600, 34, alfa(OURO_TXT, entra), 1, "GOLD CLICKER");
    }

    if (a->estourou) {
        float d0 = t - INTRO_ESTOURO;
        fundo_creditos((d0 / 0.45f > 1 ? 1 : d0 / 0.45f) * sai);
    }
    for (int i = 0; i < NPART; i++) {
        const Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        spr(p->tipo ? S_PEPITA : S_MOEDA, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->tam,
            alfa(0xFFFFFFFF, p->vida * 2.5f * sai));
    }
    for (int i = 0; i < NFLUT; i++) {
        const Flut *f = &a->flut[i];
        if (f->vida > 0) sombra(f->x, f->y, 34, alfa(0xFFFFFFFF, f->vida * 2), 1, f->s);
    }

    if (a->estourou) {
        float d = t - INTRO_ESTOURO;
        float k = d / 0.45f > 1 ? 1 : d / 0.45f;
        float pulo = k < 0.7f ? k / 0.7f * 1.18f : 1.18f - (k - 0.7f) / 0.3f * 0.18f;  /* passa e volta */
        float al = k * sai;
        const uint32_t BORDA = 0xFFE6B422, PRETO = 0xFF050505;
        /* CREDITOS */
        risco(140, 180, 350, 180, 5, alfa(BORDA, al));
        risco(930, 180, 1140, 180, 5, alfa(BORDA, al));
        hexa(640, 180, 440, 66, 34, alfa(PRETO, al), alfa(BORDA, al), 4);
        sombra(640, 180 - 16, 34, alfa(OURO_TXT, al), 1, TR("CRÉDITOS", "CRÉDITOS"));
        /* Created by + nome */
        sombra(640, 262, 44, alfa(0xFFFFFFFF, al), 1, "Created by");
        float px = 64 * pulo + 1;
        hexa(640, 385, 900, 112, 60, alfa(PRETO, al), alfa(BORDA, al), 4);
        sombra(640, 385 - px * 0.62f, px, alfa(OURO_TXT, al), 1, "reddit: pllucas5532");
        /* GOLD CLICKER */
        risco(140, 505, 380, 505, 5, alfa(BORDA, al));
        risco(900, 505, 1140, 505, 5, alfa(BORDA, al));
        hexa(640, 505, 410, 58, 30, alfa(PRETO, al), alfa(BORDA, al), 4);
        sombra(640, 505 - 15, 30, alfa(OURO_TXT, al), 1, "GOLD CLICKER");
        if (d < 0.5f) ret(-80, -60, 1440, 840, alfa(0xFFFFFFFF, 1 - d / 0.5f));    /* clarao */
    }
}


/* mundo mais evoluido do save: ultimo mundo que ja foi desbloqueado */
static int mundo_mais_evoluido(const Jogo *j)
{
    int m = 0;
    for (int i = 1; i < 5; i++) if (jogo_mundo_aberto(j, i)) m = i;
    return m;
}

static void tela_saves(const App *a)
{
    /* arte: a imagem do menu (arte/mapa_saves_*.png), sem distorcer; so o texto de tempo/dinheiro e desenhado aqui */
    static const int barra[5] = { S_MAPA_SAVES_BARRA_OURO, S_MAPA_SAVES_BARRA_CRISTAL, S_MAPA_SAVES_BARRA_LAVA, S_MAPA_SAVES_BARRA_AQUA, S_MAPA_SAVES_BARRA_ASTRO };
    static const int mundo_img[3] = { S_MAPA_SAVES_MUNDO_OURO, S_MAPA_SAVES_MUNDO_CRISTAL, S_MAPA_SAVES_MUNDO_LAVA };
    static const int titulo[3] = { S_MAPA_SAVES_TITULO1, S_MAPA_SAVES_TITULO2, S_MAPA_SAVES_TITULO3 };
    static const int topo[3] = { 268, 446, 625 };      /* topo de cada barra na imagem original 1672x941 */
    const float K = 1280.0f / 1672.0f;
    float pulso = 0.5f + 0.5f * sinf(a->t * 3);
    spr(S_MAPA_SAVES_FUNDO, 0, 0, 1280, 720, 0xFFFFFFFF);
    for (int i = 0; i < 3; i++) {
        /* o save em uso vem ao vivo do jogo; os outros, do ultimo arquivo lido */
        int ativo = a->slot_ativo == i && a->save_existe[i];
        const Jogo *j = ativo ? &a->j : &a->saves[i];
        int existe = a->save_existe[i];
        int mundo = existe ? mundo_mais_evoluido(j) : 0;
        int base_mundo = mundo > 2 ? 2 : mundo; /* reutiliza a moldura antiga sem indexar fora do atlas */
        int sel = i == a->save_sel;
        float t = (float)topo[i];
        float bx = 268 * K, by = (t - 4) * K;
        const Sprite *sb = &SPR[barra[mundo]], *st = &SPR[titulo[i]], *sm = &SPR[mundo_img[base_mundo]];
        if (sel) spr(S_BRILHO, bx - 30, by - 22, sb->w + 60, sb->h + 44, alfa(0xFFFFC040, 0.35f + 0.25f * pulso));
        spr(barra[mundo], bx, by, sb->w, sb->h, sel ? 0xFFFFFFFF : 0xFFA8A8A8);
        spr(titulo[i], 940 * K, (t + 14) * K, st->w, st->h, sel ? 0xFFFFFFFF : 0xFFBBBBBB);
        if (mundo < 3)
            spr(mundo_img[base_mundo], 900 * K, (t + 76) * K, sm->w, sm->h, sel ? 0xFFFFFFFF : 0xFFBBBBBB);
        else    /* sem arte propria: so o nome, sem retangulo */
            sombra(1078 * K, (t + 78) * K, 30, sel ? 0xFFFFE45A : 0xFFC0AC44, 1,
                   mundo == 4 ? "Mundo Celestial" : TR("Mundo Aquático", "Mundo Acuático"));
        char linha[96], din[32];
        if (existe) {
            double valor = mundo == 4 ? j->astros : mundo == 3 ? j->corais : mundo == 2 ? j->magma : mundo == 1 ? j->cristal : j->ouro;
            const char *moeda = mundo == 4 ? TR("Estrelas", "Estrellas") : mundo == 3 ? "Corais" : mundo == 2 ? "Lava" : mundo == 1 ? TR("Cristal", "Cristal") : TR("Ouro", "Oro");
            int seg = (int)j->segundos;
            formatar(valor, din, sizeof din);
            snprintf(linha, sizeof linha, TR("%dh %02dmin  |  %s: %s", "%dh %02dmin  |  %s: %s"), seg / 3600, seg / 60 % 60, moeda, din);
        } else snprintf(linha, sizeof linha, "%s", TR("Novo jogo", "Nueva partida"));
        txt(1078 * K, (t + 118) * K, 15, sel ? 0xFFFFF1D2 : 0xFFC8BCAC, 1, linha);
        if (sel) {
            float b = 5 * pulso, cy = by + sb->h / 2;
            spr(S_MOEDA, bx - 46 - b, cy - 18, 36, 36, 0xFFFFFFFF);
            spr(S_MOEDA, bx + sb->w + 10 + b, cy - 18, 36, 36, 0xFFFFFFFF);
        }
    }
}

/* ouro por extenso com pontos (1.000.000), como na arte; numero gigante cai no formato curto do jogo */
static void ouro_cheio(double v, char *o, size_t cap)
{
    if (v < 0 || v >= 1e15) { formatar(v, o, cap); return; }
    unsigned long long x = (unsigned long long)v;
    char t[32]; int n = snprintf(t, sizeof t, "%llu", x), k = 0;
    char r[48];
    for (int i = 0; i < n; i++) {
        if (i && (n - i) % 3 == 0) r[k++] = '.';
        r[k++] = t[i];
    }
    r[k] = 0;
    snprintf(o, cap, "%s", r);
}

static void tela_ranking(const App *a)
{
    /* arte: arte/mapa_ranking.png (1672x941 original). Aqui so entram nomes, ouro e a posicao do jogador. */
    static const float CY[5] = { 333, 437, 528, 614, 696 };      /* centro de cada linha na imagem original */
    const float K = 1280.0f / 1672.0f;
    char s[64], n[32];
    float pulso = 0.5f + 0.5f * sinf(a->t * 3);
    ret(0, 0, 1280, 720, 0xFF080410);
    spr(S_MAPA_RANKING, 0, 0, 1280, 720, 0xFFFFFFFF);

    /* mundos 2 a 5: cobre os textos e moedas de ouro da arte */
    if (a->rank_mundo) {
        static const char *const TOT[4][2] = { { "Cristal Total", "Cristal Total" }, { "Lava Total", "Lava Total" }, { "Coral Total", "Coral Total" }, { "Estrelas", "Estrellas" } };
        static const char *const SEU[4][2] = { { "Seu Cristal:", "Tu Cristal:" }, { "Sua Lava:", "Tu Lava:" }, { "Seu Coral:", "Tu Coral:" }, { "Suas Estrelas:", "Tus Estrellas:" } };
        int w = a->rank_mundo - 1;
        caixa(868, 151, 250, 50, 4, 0xFFFED102);
        sombra(990, 164, 26, 0xFFFFFFFF, 1, TR(TOT[w][0], TOT[w][1]));
        caixa(654, 583, 206, 52, 4, 0xFFF7A108);
        sombra(755, 596, w == 3 ? 22 : 26, 0xFFFFFFFF, 1, TR(SEU[w][0], SEU[w][1]));
        static const float IY[6] = { 254, 333, 402, 469, 530, 609 };
        for (int i = 0; i < 6; i++) {
            /* medalhao: aro dourado e fundo na cor do mundo, cobrindo a moeda de ouro da arte */
            static const uint32_t FUNDO[4] = { 0xFF12406A, 0xFF5A160C, 0xFF0A4A55, 0xFF241650 };
            float y = IY[i] - 28;
            caixa(1090, y, 56, 56, 28, 0xFFFFD23C);
            caixa(1094, y + 4, 48, 48, 24, FUNDO[w]);
            float x = 1097, iy = y + 7;
            if (w == 0) gema(a->t, x, iy, 42, 1);
            else if (w == 1) rocha(a->t, x, iy, 42, 1);
            else if (w == 2) coral_icone(a->t, x, iy, 42, 1);
            else estrela_icone(a->t, x, iy, 42, 1);
        }
    }

    if (a->rank_estado == RANK_CARREGANDO) {
        spr_rot(S_RAIOS, 640, 330, 150, a->t * 2, 0x60FFD860);
        sombra(640, 312, 26, 0xFFFFFFFF, 1, TR("Conectando...", "Conectando..."));
    } else if (a->rank_estado == RANK_SEM_CHAVE) {
        sombra(640, 300, 24, 0xFFFFB0A0, 1, TR("Ranking ainda não configurado.", "Ranking aún no configurado."));
        sombra(640, 340, 18, 0xFFE8E4F0, 1, TR("Coloque as chaves do dreamlo em rede_config.h", "Pon las claves de dreamlo en rede_config.h"));
    } else if (a->rank_estado == RANK_ERRO) {
        sombra(640, 300, 24, 0xFFFFB0A0, 1, TR("Sem conexão com o servidor.", "Sin conexión con el servidor."));
        sombra(640, 340, 18, 0xFFE8E4F0, 1, TR("Internet lenta? Aperte Y para tentar de novo.", "¿Internet lenta? Pulsa Y para reintentar."));
        snprintf(s, sizeof s, TR("Código do erro: %d", "Código de error: %d"), a->rank_erro);
        sombra(640, 372, 16, 0xFFC8BCAC, 1, s);
    } else if (a->rank_n == 0) {
        sombra(640, 312, 24, 0xFFFFFFFF, 1, TR("Ninguém no ranking ainda. Seja o primeiro!", "Nadie en el ranking todavía. Sé el primero!"));
    } else {
        for (int i = 0; i < a->rank_n && i < 5; i++) {
            float cy = CY[i] * K;
            int eu = a->rank_eu[0] && strcmp(a->rank[i].nome, a->rank_eu) == 0;
            if (eu) caixa(395 * K, cy - 30 * K, 740 * K, 60 * K, 10, alfa(0xFF60E060, 0.10f + 0.14f * pulso));
            uint32_t c = eu ? 0xFFFFF060 : 0xFFFFFFFF;
            sombra(422 * K, cy - 18, 30, c, 0, a->rank[i].nome);
            ouro_cheio(a->rank[i].pontos, n, sizeof n);
            sombra((i < 1 ? 1412 : 1396) * K, cy - 18, 30, c, 2, n);
        }
    }

    /* rodape: posicao e ouro do jogador (o maior ouro total entre os 3 saves) */
    {
        int pos = 0;
        for (int i = 0; i < a->rank_n && i < RANK_MAX; i++)
            if (a->rank_eu[0] && strcmp(a->rank[i].nome, a->rank_eu) == 0) { pos = i + 1; break; }
        if (pos) snprintf(s, sizeof s, "%dº", pos); else snprintf(s, sizeof s, "--");
        sombra(692 * K, 797 * K - 28, 46, 0xFFFFF020, 1, s);
        ouro_cheio(a->rank_pontos, n, sizeof n);
        float fs = 34, larg = txt_larg(fs, n), livre = 235;     /* o "Seu Ouro:" ja vem na arte: o numero nao pode passar dele */
        if (larg > livre) {
            fs = fs * livre / larg;
            if (fs < 22) { formatar(a->rank_pontos, n, sizeof n); fs = 34; }
        }
        sombra(1415 * K, 797 * K - 20, fs, 0xFFFFF020, 2, n);
    }
    float x = 100;
    botao(x, 676, "Y", 0xFFC99A10, TR("Atualizar", "Actualizar"), &x);
    botao(x + 30, 676, "LB", 0xFF505060, "", &x);
    for (int w = 0; w < 5; w++) {
        static const char *const M[5] = { "Mundo 1", "Mundo 2", "Mundo 3", "Mundo 4", "Mundo 5" };
        caixa(x + 10, 672, 90, 36, 10, w == a->rank_mundo ? 0xFFF5B82E : 0xC0322442);
        sombra(x + 55, 678, 18, 0xFFFFFFFF, 1, M[w]);
        x += 98;
    }
    botao(x + 20, 676, "RB", 0xFF505060, "", &x);
    if (!a->rank_eu[0]) txt(x, 680, 16, 0xFFC8BCAC, 0, TR("Entre num perfil do Xbox para aparecer", "Inicia sesión en un perfil para aparecer"));
}

/* tela Creditos aberta pelo botao do lobby: o mesmo quadro final da abertura */
static void tela_creditos_lobby(const App *a)
{
    const uint32_t BORDA = 0xFFE6B422, PRETO = 0xFF050505, OPACO = 0xFFFFFFFF;
    float pulo = 1 + 0.03f * sinf(a->t * 3);
    fundo_creditos(1);
    risco(140, 180, 350, 180, 5, BORDA);
    risco(930, 180, 1140, 180, 5, BORDA);
    hexa(640, 180, 440, 66, 34, PRETO, BORDA, 4);
    sombra(640, 180 - 16, 34, OURO_TXT, 1, TR("CRÉDITOS", "CRÉDITOS"));
    sombra(640, 262, 44, OPACO, 1, "Created by");
    hexa(640, 385, 900, 112, 60, PRETO, BORDA, 4);
    sombra(640, 385 - 64 * pulo * 0.62f, 64 * pulo, OURO_TXT, 1, "reddit: pllucas5532");
    risco(140, 505, 380, 505, 5, BORDA);
    risco(900, 505, 1140, 505, 5, BORDA);
    hexa(640, 505, 410, 58, 30, PRETO, BORDA, 4);
    sombra(640, 505 - 15, 30, OURO_TXT, 1, "GOLD CLICKER");
    botao(560, 640, "B", 0xFFB84040, TR("Voltar", "Volver"), 0);
}

static void tela_lobby(const App *a)
{
    const Jogo *j = &a->j;
    char s[96], n[32];
    float t = a->t, pulso = 0.5f + 0.5f * sinf(t * 2.5f);
    /* a arte do lobby (arte/mapa_lobby_fundo.png) ja traz titulo, moeda, botoes e dicas */
    static const float BY[5][2] = { { 302, 375 }, { 392, 459 }, { 472, 540 }, { 552, 620 }, { 632, 700 } };
    const float BX0 = 683, BX1 = 1122;
    spr(S_MAPA_LOBBY_FUNDO, 0, 0, 1280, 720, 0xFFFFFFFF);
    /* brilho pulsando atras da moeda */
    spr(S_BRILHO, 335 - 230, 446 - 230, 460, 460, alfa(0x50FFB428, 0.25f + 0.55f * pulso + 0.35f * a->aperto));
    spr_rot(S_RAIOS, 335, 446, 520, t * 0.25f, 0x28FFD860);
    /* a moeda do lobby afunda quando a mao bate e volta */
    {
        float lado = 262 * (1 - 0.07f * a->aperto);
        spr(S_MAPA_LOBBY_MOEDA, 335 - lado / 2, 446 - lado / 2, lado, lado, 0xFFFFFFFF);
        /* mao: espera, desce rapido ate a moeda, fica um instante e volta */
        float p = a->lobby_fase, d;
        if (p < LOBBY_BATE - 0.20f) d = 1;
        else if (p < LOBBY_BATE) { float k = (p - (LOBBY_BATE - 0.20f)) / 0.20f; d = 1 - k * k; }
        else if (p < LOBBY_BATE + 0.10f) d = 0;
        else if (p < LOBBY_BATE + 0.35f) { float k = (p - (LOBBY_BATE + 0.10f)) / 0.25f; d = 1 - (1 - k) * (1 - k); }
        else d = 1;
        spr(S_MAPA_LOBBY_MAO, 414 + 26 * d, 505 + 30 * d, 66, 80, 0xFFFFFFFF);
    }
    for (int i = 0; i < NFLUT; i++) {      /* os +1 dourados que sobem */
        const Flut *f = &a->flut[i];
        if (f->vida > 0) sombra(f->x, f->y, 34, alfa(0xFFFFD23C, f->vida * 2), 1, f->s);
    }

    /* botao escolhido: brilho dourado e moedinhas dos dois lados */
    int sel = a->lobby_sel;
    if (sel >= 0 && sel < 5) {
        float y0 = BY[sel][0], h = BY[sel][1] - BY[sel][0], cy = y0 + h / 2;
        spr(S_BRILHO, BX0 - 40, y0 - 34, BX1 - BX0 + 80, h + 68, alfa(0xFFFFC040, 0.30f + 0.22f * pulso));
        float b = 6 * pulso;
        spr(S_MOEDA, BX0 - 52 - b, cy - 19, 38, 38, 0xFFFFFFFF);
        spr(S_MOEDA, BX1 + 14 + b, cy - 19, 38, 38, 0xFFFFFFFF);
    }
    formatar(j->total_geral, n, sizeof n);
    snprintf(s, sizeof s, TR("Ouro total: %s   Prestígios: %u", "Oro total: %s   Prestigios: %u"), n, (unsigned)j->prestigios);
    txt(335, 640, 17, 0xE0F4E8D0, 1, s);
    sombra(20, 688, 22, 0xFFE6B422, 0, "Created by reddit: pllucas5532");
}

static void interruptor(float x, float y, int on)
{
    const float w = 249, h = 64;
    caixa(x, y, w, h, h / 2, on ? 0xFF2BD050 : 0xFF6E6884);
    caixa(x + 4, y + 4, w - 8, h - 8, h / 2 - 4, on ? 0xFF179A33 : 0xFF4A435E);
    const char *t = on ? TR("Ligado", "Activado") : TR("Desligado", "Desactivado");
    txt(on ? x + 84 : x + w - 84, y + 16, 26, 0xFFFFFFFF, 1, t);
    caixa(on ? x + w - 60 : x + 6, y + 6, 52, 52, 26, 0xFFFFFFFF);
}

static void tela_config(const App *a)
{
    const Jogo *j = &a->j;
    float pulso = 0.5f + 0.5f * sinf(a->t * 3);
    static const float RY[3][2] = { { 233, 337 }, { 341, 440 }, { 444, 544 } };
    spr(S_MAPA_CONFIG, 0, 0, 1280, 720, 0xFFFFFFFF);
    int sel = a->config_sel;
    if (sel < 3) {
        float y = RY[sel][0], h = RY[sel][1] - RY[sel][0];
        caixa(142, y, 999, h, 14, alfa(0xFFF5B82E, 0.10f + 0.10f * pulso));
        ret(142, y, 999, 3, alfa(0xFFF5B82E, 0.7f)); ret(142, y + h - 3, 999, 3, alfa(0xFFF5B82E, 0.7f));
        ret(142, y, 3, h, alfa(0xFFF5B82E, 0.7f)); ret(1138, y, 3, h, alfa(0xFFF5B82E, 0.7f));
    } else {
        float x = sel == 3 ? 188 : 727, w = 402 - (sel == 3 ? 0 : 33), y = 593, h = 85;
        spr(S_BRILHO, x - 40, y - 34, w + 80, h + 68, alfa(0xFFFFC040, 0.30f + 0.25f * pulso));
    }
    interruptor(865, 257, j->musica);
    interruptor(865, 359, j->efeitos);
    sombra(935, 480, 26, 0xFFFFFFFF, 1, j->idioma ? "Español" : "Português");
}

static void tela_atualizacao(const App *a)
{
    int u = atualizador_estado();
    if (u == ATU_DISPONIVEL && a->update_oculto) return;
    if (u == ATU_ERRO_DOWNLOAD && a->update_oculto) return;
    if (u != ATU_DISPONIVEL && u != ATU_BAIXANDO && u != ATU_PRONTO && u != ATU_ERRO_DOWNLOAD) return;

    /* Janela ilustrada em PNG com transparência real. Os números não ficam
       gravados na arte: são desenhados usando a versão compilada e o manifesto. */
    spr(S_MAPA_ATUALIZACAO, 140, 18, 1000, 682, 0xFFFFFFFF);

    if (u == ATU_DISPONIVEL) {
        char atual[48], nova[48];
        snprintf(atual, sizeof atual, "v%s", GOLD_CLICKER_VERSION);
        snprintf(nova, sizeof nova, "v%s", atualizador_versao());
        /* centro de cada quadro da arte (900x613 -> 1000x682 em 140,18): x = 140 + 219*1.111 e 140 + 681*1.111 */
        txt(383, 254, 36, 0xFFFFFFFF, 1, atual);
        txt(897, 254, 36, 0xFFFFFF35, 1, nova);
    } else if (u == ATU_BAIXANDO) {
        float p = atualizador_progresso();
        char linha[64];
        snprintf(linha, sizeof linha, "BAIXANDO ATUALIZACAO... %.0f%%", p * 100.0f);
        txt(640, 390, 30, 0xFFFFD35A, 1, linha);
        caixa(275, 555, 730, 20, 10, 0xFF332719);
        caixa(280, 559, 720 * p, 12, 6, 0xFF29B85B);
        txt(640, 600, 18, 0xFFFFFFFF, 1, "Nao desligue o console durante o download.");
    } else if (u == ATU_PRONTO) {
        txt(640, 390, 28, 0xFF65E58A, 1, "ATUALIZACAO BAIXADA! Aperte A para reabrir o jogo.");
    } else {
        txt(640, 390, 27, 0xFFFF7777, 1, "FALHA NA ATUALIZACAO");
        txt(640, 435, 20, 0xFFFFFFFF, 1, "Verifique a internet e tente novamente depois.");
    }
}

void app_desenhar(const App *a)
{
    g_idioma = a->j.idioma;
    fundo(a);
    if (a->intro_t > 0) { tela_creditos(a); return; }
    if (a->lobby) {
        if (a->tela_saves) tela_saves(a);
        else if (a->creditos) tela_creditos_lobby(a);
        else if (a->config) tela_config(a);
        else if (a->mapa) tela_mapa(a);
        else tela_lobby(a);
        if (a->ranking) tela_ranking(a);
        if (a->pausa) tela_pausa(a);
        tela_atualizacao(a);
        return;
    }
    lado_moeda(a);
    painel(a);
    float x = 56;
    botao(x, 672, "A", 0xFF3C9A3C, "", 0);
    botao(x + 36, 672, "LT", 0xFF6A6478, "", 0);
    botao(x + 82, 672, "RT", 0xFF6A6478, TR("Clicar", "Clic"), &x);
    botao(x, 672, "X", 0xFF2F6FD0, TR("Comprar", "Comprar"), &x);
    botao(x, 672, "Y", 0xFFC99A10, "Pepita", &x);
    {
        char q[16], t[40];
        qtd_nome(a->qtd, q, sizeof q);
        snprintf(t, sizeof t, "%s %s", TR("Qtd:", "Cant.:"), q);
        botao(x, 672, "B", 0xFFB84040, t, &x);
    }
    botao(x, 672, "LB", 0xFF6A6478, "", 0);
    botao(x + 46, 672, "RB", 0xFF6A6478, TR("Abas", "Pestañas"), &x);
    botao(x, 672, "START", 0xFF6A6478, TR("Pausa", "Pausa"), &x);
    botao(x, 672, "BACK", 0xFF6A6478, TR("Mapa", "Mapa"), &x);
    fogo_frente(a);
    if (a->aviso_t > 0) {
        float al = a->aviso_t > 0.4f ? 1 : a->aviso_t / 0.4f;
        caixa(70, 190, 460, 76, 14, alfa(0xF02A1C3C, al));
        txt(300, 200, 24, alfa(OURO_TXT, al), 1, a->aviso);
        txt(300, 234, 18, alfa(0xFFFFFFFF, al), 1, a->aviso2);
    }
    if (a->mapa) tela_mapa(a);
    if (a->ranking) tela_ranking(a);
    if (a->pausa) tela_pausa(a);
    if (a->volta) tela_volta(a);
    if (a->salvo_t > 0) {                      /* por cima de tudo, no canto */
        float al = a->salvo_t > 0.4f ? 1 : a->salvo_t / 0.4f;
        caixa(1020, 668, 212, 36, 12, alfa(a->salvo_ok ? 0xF0245A30 : 0xF08A2A20, al));
        txt(1126, 676, 19, alfa(0xFFFFFFFF, al), 1, a->salvo_ok ? TR("Jogo salvo", "Partida guardada") : TR("Erro ao salvar", "Error al guardar"));
    }
    tela_atualizacao(a);
}
