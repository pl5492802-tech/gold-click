/* Musica de fundo: 3 faixas tocadas em sequencia, sintetizadas em tempo real a partir de
   notas (musica_dados.h, gerado por compor.py). Nao depende do console. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "musica.h"

enum { K_SENO, K_TRI, K_PLUCK, K_QUAD, K_PAD, K_SINO, K_BUMBO, K_CHIM };
#define ECO 0x80                         /* bit do tipo: a nota tambem vai para o eco */

typedef struct {
    uint16_t passo;                      /* colcheia desde o inicio da faixa */
    uint8_t nota, tipo;                  /* nota MIDI; K_* | ECO */
    uint16_t vol;                        /* volume x 10000 */
    uint16_t att, dec;                   /* ms: ataque; queda (no K_PAD: duracao) */
} Ev;
typedef struct { const Ev *ev; int n, passos; float bpm, ganho; } Faixa;

#include "musica_dados.h"

#define NFAIXAS ((int)(sizeof FAIXAS / sizeof *FAIXAS))
#define NV 40
#define BLOCO 512
#define MESTRE 0.35f                     /* a musica fica abaixo dos efeitos */
#define PI2 6.2831853f
#define ECO_SEG 0.375f
#define ECO_FB 0.33f
#define ECO_MIX 0.45f

typedef struct {
    uint8_t viva, tipo, eco;
    float f0, f1, f2, d0, d1, d2;        /* fases e passos (rad/amostra) */
    float g1, g2, q1, q2;                /* ganho das parciais e queda por amostra */
    float vol, env, q, rel, ke, ant;
    int t, att, dur;
} V;

static V voz[NV];
static float seco[BLOCO], envio[BLOCO];
static float linha[32768];
static int taxa = 48000, tam_linha, ip_linha;
static volatile int ligada;
static int ativa, faixa, passo, evi;
static int64_t pos;
static double prox, spp;
static float fade;
static uint32_t ruido = 12345u;
#ifdef MUSICA_TESTE
int musica_travada;
#endif

static float acaso(void)                 /* -1..1 */
{
    ruido = ruido * 1664525u + 1013904223u;
    return (float)(int32_t)ruido * (1.0f / 2147483648.0f);
}

static void zerar(void)
{
    memset(voz, 0, sizeof voz);
    memset(linha, 0, sizeof linha);
    ip_linha = 0;
}

static void comecar(int f)
{
    faixa = f;
    passo = 0; evi = 0;
    spp = 60.0 / FAIXAS[f].bpm / 2.0 * taxa;
}

void musica_iniciar(int taxa_hz)
{
    taxa = taxa_hz > 8000 ? taxa_hz : 48000;
    tam_linha = (int)(ECO_SEG * taxa);
    if (tam_linha > 32768) tam_linha = 32768;
    zerar();
    pos = 0; prox = 0; fade = 0; ativa = 0;
    comecar(0);
}

void musica_ligar(int l) { ligada = l != 0; }

void musica_faixa(int f)
{
    zerar();
    pos = 0; prox = 0;
    comecar(((f % NFAIXAS) + NFAIXAS) % NFAIXAS);
}

static void nova(const Ev *e)
{
    V *v = 0;
    float melhor = 1e9f;
    for (int i = 0; i < NV; i++) {
        if (!voz[i].viva) { v = &voz[i]; break; }
        float forca = voz[i].vol * voz[i].env;
        if (forca < melhor) { melhor = forca; v = &voz[i]; }
    }
    memset(v, 0, sizeof *v);
    v->viva = 1;
    v->tipo = e->tipo & 0x7F;
    v->eco = (e->tipo & ECO) != 0;
    v->vol = e->vol / 10000.0f;
    v->env = 1.0f; v->q = 1.0f; v->rel = 1.0f; v->q1 = v->q2 = 1.0f;
    v->att = e->att * taxa / 1000;
    float seg = e->dec / 1000.0f;
    float hz = 440.0f * powf(2.0f, ((int)e->nota - 69) / 12.0f);
    v->d0 = PI2 * hz / taxa;
    switch (v->tipo) {
    case K_SENO:  v->d1 = 2 * v->d0; v->g1 = 0.15f; break;
    case K_PLUCK: v->d1 = 2 * v->d0; v->g1 = 0.3f; v->q1 = expf(-12.0f / taxa); break;
    case K_PAD:   v->d1 = v->d0 * 1.004f; v->g1 = 1.0f; v->dur = (int)(seg * taxa); v->rel = expf(-8.0f / taxa); break;
    case K_SINO:  v->d1 = v->d0 * 2.76f; v->g1 = 0.45f; v->q1 = expf(-7.0f / taxa);
                  v->d2 = v->d0 * 5.4f;  v->g2 = 0.2f;  v->q2 = expf(-12.0f / taxa); break;
    case K_BUMBO: v->q = expf(-18.0f / taxa); v->q2 = expf(-30.0f / taxa); v->ke = 1.0f; break;
    case K_CHIM:  v->q = expf(-70.0f / taxa); break;
    default: break;
    }
    if (v->tipo <= K_QUAD || v->tipo == K_SINO) v->q = expf(-3.0f / (seg * taxa));
}

static void disparar(void)
{
    const Faixa *fx = &FAIXAS[faixa];
    if (passo >= fx->passos) {
#ifdef MUSICA_TESTE
        if (musica_travada) { passo = 0; evi = 0; }
        else
#endif
        comecar((faixa + 1) % NFAIXAS);
        fx = &FAIXAS[faixa];
    }
    while (evi < fx->n && fx->ev[evi].passo == passo) nova(&fx->ev[evi++]);
    passo++;
    prox += spp;
}

static float tri(float f)
{
    float x = f * (1.0f / PI2);
    return x < 0.25f ? 4 * x : x < 0.75f ? 2 - 4 * x : 4 * x - 4;
}

static float duro(float x)               /* ~tanh */
{
    if (x > 3) return 1;
    if (x < -3) return -1;
    return x * (27 + x * x) / (27 + 9 * x * x);
}

static void render(int ini, int len)
{
    for (int k = 0; k < NV; k++) {
        V *v = &voz[k];
        if (!v->viva) continue;
        for (int i = ini; i < ini + len; i++) {
            float a = v->t < v->att ? (float)v->t / (float)v->att : 1.0f;
            float w;
            switch (v->tipo) {
            case K_TRI: w = tri(v->f0); break;
            case K_QUAD: w = duro(3.0f * sinf(v->f0)) * 0.6f; break;
            case K_BUMBO:
                w = sinf(v->f0);
                v->f0 += PI2 * (55.0f + 45.0f * v->ke) / taxa;
                v->ke *= v->q2;
                if (v->f0 > PI2) v->f0 -= PI2;
                break;
            case K_CHIM: { float r = acaso() * 1.7321f; w = r - v->ant; v->ant = r; } break;
            default:
                w = sinf(v->f0) + v->g1 * sinf(v->f1);
                if (v->g2 > 0) w += v->g2 * sinf(v->f2);
                break;
            }
            float s = w * a * v->env * v->vol;
            seco[i] += s;
            if (v->eco) envio[i] += s;
            if (v->tipo == K_PAD) { if (v->t >= v->dur) v->env *= v->rel; }
            else v->env *= v->q;
            v->g1 *= v->q1; v->g2 *= v->q2;
            if (v->tipo != K_BUMBO) {
                v->f0 += v->d0; if (v->f0 > PI2) v->f0 -= PI2;
            }
            v->f1 += v->d1; if (v->f1 > PI2) v->f1 -= PI2;
            v->f2 += v->d2; if (v->f2 > PI2) v->f2 -= PI2;
            v->t++;
        }
        if (v->vol * v->env < 0.0003f && v->t > v->att) v->viva = 0;
    }
}

static void bloco(float *mono, int n)
{
    memset(seco, 0, n * sizeof *seco);
    memset(envio, 0, n * sizeof *envio);
    int i = 0;
    while (i < n) {
        while ((double)pos >= prox) disparar();
        int len = (int)(prox - (double)pos);
        if (len < 1) len = 1;
        if (len > n - i) len = n - i;
        render(i, len);
        i += len; pos += len;
    }
    float ganho = FAIXAS[faixa].ganho * MESTRE;
    float inc = 1.0f / (2.0f * taxa);
    for (i = 0; i < n; i++) {
        float eco = linha[ip_linha];
        linha[ip_linha] = envio[i] + eco * ECO_FB;
        if (++ip_linha >= tam_linha) ip_linha = 0;
        if (fade < 1.0f) fade += inc;
        mono[i] += (seco[i] + eco * ECO_MIX) * ganho * (fade < 1.0f ? fade : 1.0f);
    }
}

void musica_mixar(float *mono, int n)
{
    if (!ligada) {
        if (ativa) { zerar(); ativa = 0; }
        return;
    }
    if (!ativa) { ativa = 1; fade = 0; }
    for (int i = 0; i < n; i += BLOCO) bloco(mono + i, n - i < BLOCO ? n - i : BLOCO);
}
