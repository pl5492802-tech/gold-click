#include <math.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "gfx.h"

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
static void gema(float t, float x, float y, float lado, float al)
{
    float s = lado / 2, cx = x + s, cy = y + s;
    const uint32_t c = 0x38C8F0;
    float bx = cx, by = cy + 0.80f * s;
    float lx = cx - 0.85f * s, ly = cy - 0.15f * s, rx = cx + 0.85f * s;
    float tlx = cx - 0.42f * s, trx = cx + 0.42f * s, ty = cy - 0.62f * s;
    float m1 = cx - 0.28f * s, m2 = cx + 0.28f * s;
    tri(lx - 0.05f * s, ly, bx, by + 0.07f * s, rx + 0.05f * s, ly, tom(0x0A3A60, 1, al));       /* contorno */
    tri(lx - 0.05f * s, ly, tlx - 0.03f * s, ty - 0.05f * s, rx + 0.05f * s, ly, tom(0x0A3A60, 1, al));
    tri(tlx - 0.03f * s, ty - 0.05f * s, trx + 0.03f * s, ty - 0.05f * s, rx + 0.05f * s, ly, tom(0x0A3A60, 1, al));
    tri(tlx, ty, trx, ty, m1, ly, tom(c, 1.55f, al));     /* mesa */
    tri(trx, ty, m2, ly, m1, ly, tom(c, 1.35f, al));
    tri(lx, ly, tlx, ty, m1, ly, tom(c, 1.15f, al));
    tri(trx, ty, rx, ly, m2, ly, tom(c, 0.85f, al));
    tri(lx, ly, m1, ly, bx, by, tom(c, 0.75f, al));     /* pavilhao */
    tri(m1, ly, m2, ly, bx, by, tom(c, 1.2f, al));
    tri(m2, ly, rx, ly, bx, by, tom(c, 0.55f, al));
    float b = 0.5f + 0.5f * sinf(t * 2.3f);         /* brilho que pisca */
    spr(S_BRILHO, tlx - 0.15f * s, ty - 0.2f * s, 0.6f * s, 0.6f * s, 0x00FFFFFF | (uint32_t)(200 * al * b) << 24);
}

#define LAVA_TXT 0xFFFF8A3C

/* rocha de magma: poligono escuro com o miolo brilhando */
static void rocha(float t, float x, float y, float lado, float al)
{
    static const float r[10] = { 0.93f, 0.80f, 0.97f, 0.84f, 0.95f, 0.78f, 0.92f, 0.86f, 0.98f, 0.82f };
    float s = lado / 2, cx = x + s, cy = y + s, pulso = 0.75f + 0.25f * sinf(t * 3.1f);
    for (int camada = 0; camada < 3; camada++) {
        float k = camada == 0 ? 1.0f : camada == 1 ? 0.62f : 0.34f;
        uint32_t cor = camada == 0 ? tom(0x3A1C14, 1, al) : camada == 1 ? tom(0xE04A10, pulso, al) : tom(0xFFC040, pulso + 0.15f, al);
        for (int i = 0; i < 10; i++) {
            float a0 = i * 0.6283f + t * 0.05f, a1 = (i + 1) * 0.6283f + t * 0.05f;
            float r0 = r[i] * k * s, r1 = r[(i + 1) % 10] * k * s;
            tri(cx, cy, cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a1) * r1, cy + sinf(a1) * r1, cor);
        }
    }
    for (int i = 0; i < 5; i++) {     /* rachaduras quentes saindo do miolo */
        float a = i * 1.2566f + 0.4f, e = s * 0.05f;
        float x0 = cx + cosf(a) * s * 0.3f, y0 = cy + sinf(a) * s * 0.3f;
        float x1 = cx + cosf(a + 0.25f) * s * 0.85f, y1 = cy + sinf(a + 0.25f) * s * 0.85f;
        tri(x0 - e, y0, x0 + e, y0 + e, x1, y1, tom(0xFF7020, pulso, al));
    }
    spr(S_BRILHO, x - lado * 0.1f, y - lado * 0.1f, lado * 1.2f, lado * 1.2f, 0x00FF7020 | (uint32_t)(90 * al * pulso) << 24);
}

/* moeda no mundo do ouro, cristal no mundo de cristal, rocha no de lava */
static void icone_mundo(const Jogo *j, float t, float x, float y, float lado, float al);

static void icone_mundo(const Jogo *j, float t, float x, float y, float lado, float al)
{
    if (j->mundo == 2 && lado < 60) {   /* brasa pequena: 2 sprites, mais leve para o console */
        spr(S_BOLA, x, y, lado, lado, tom(0xC03010, 1, al));
        spr(S_BOLA, x + lado * 0.25f, y + lado * 0.25f, lado * 0.5f, lado * 0.5f, tom(0xFFC040, 1, al));
    } else if (j->mundo == 2) rocha(t, x, y, lado, al);
    else if (j->mundo) gema(t, x, y, lado, al);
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

static int mundo_atual;   /* copia de a->j.mundo para linhas() */

static int linhas(int aba)
{
    return aba == ABA_GARIMPO ? NGER : aba == ABA_PODERES ? (mundo_atual == 2 ? NPODL : mundo_atual ? NPODC : NPOD) : aba == ABA_CONQUISTAS ? NCONQ : aba == ABA_OFFLINE ? 2 : 1;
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

static void pausa(App *a, unsigned novo)
{
    if (novo & (C_START | C_B)) { a->pausa = 0; a->gravar = 1; return; }
    if (novo & C_CIMA) a->pausa_sel = (a->pausa_sel + 7) % 8;
    if (novo & C_BAIXO) a->pausa_sel = (a->pausa_sel + 1) % 8;
    if (!(novo & C_A)) return;
    if (a->pausa_sel == 0) a->pausa = 0;
    else if (a->pausa_sel == 1) { }               /* salvar agora: so o pedido abaixo */
    else if (a->pausa_sel == 2) a->j.efeitos ^= 1;
    else if (a->pausa_sel == 3) a->j.musica ^= 1;
    else if (a->pausa_sel == 4) a->j.vibracao ^= 1;
    else if (a->pausa_sel == 5) { a->pausa = 0; a->mapa = 1; a->mapa_sel = a->j.mundo; }
    else if (a->pausa_sel == 6) { a->j.idioma ^= 1; g_idioma = a->j.idioma; }
    else a->sair = 1;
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
    if (novo & (C_ESQ | C_CIMA | C_LB)) a->mapa_sel = (a->mapa_sel + 2) % 3;
    if (novo & (C_DIR | C_BAIXO | C_RB)) a->mapa_sel = (a->mapa_sel + 1) % 3;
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
                if (m == 2) avisar(a, TR("MUNDO DE LAVA", "MUNDO DE LAVA"), TR("Cada máquina de lava dá +2% de cristal", "Cada máquina de lava da +2% de cristal"));
                else if (m == 1) avisar(a, TR("MUNDO DE CRISTAL", "MUNDO DE CRISTAL"), TR("Cada máquina de cristal dá +2% de ouro", "Cada máquina de cristal da +2% de oro"));
                else avisar(a, TR("MUNDO DO OURO", "MUNDO DEL ORO"), TR("De volta à mina de ouro", "De vuelta a la mina de oro"));
            }
        }
    }
    (void)dt;
}

/* lobby: Jogar, Mapa dos mundos, Configuracoes, Sair */
static void lobby_passo(App *a, unsigned novo, float dt)
{
    if (a->pausa) {
        pausa(a, novo);
        return;
    }
    if (a->tela_saves) {
        if (novo & (C_B | C_BACK)) { a->tela_saves = 0; return; }
        if (novo & (C_CIMA | C_ESQ | C_LB)) a->save_sel = (a->save_sel + 2) % 3;
        if (novo & (C_BAIXO | C_DIR | C_RB)) a->save_sel = (a->save_sel + 1) % 3;
        if (novo & C_A) a->slot_pedido = a->save_sel + 1;
        return;
    }
    if (a->ranking) {
        if (novo & (C_B | C_BACK)) a->ranking = 0;
        else if ((novo & C_Y) && a->rank_estado != RANK_CARREGANDO) { a->rank_pedir = 1; a->rank_estado = RANK_CARREGANDO; }
        return;
    }
    if (a->mapa) {
        int antes = a->j.mundo;
        if ((a->mapa_neg -= dt) < 0) a->mapa_neg = 0;
        mapa_passo(a, novo, dt);
        if (!a->mapa && (novo & C_A) && (a->j.mundo != antes || a->mapa_sel == a->j.mundo)) a->lobby = 0;
        return;
    }
    if (novo & C_CIMA) a->lobby_sel = (a->lobby_sel + 3) % 4;
    if (novo & C_BAIXO) a->lobby_sel = (a->lobby_sel + 1) % 4;
    if (novo & C_START) { a->lobby = 0; return; }
    if (novo & C_Y) {                    /* ranking mundial */
        double m = 0;
        for (int i = 0; i < 3; i++) {
            const Jogo *j = a->slot_ativo == i ? &a->j : &a->saves[i];
            if ((a->save_existe[i] || a->slot_ativo == i) && j->total_geral > m) m = j->total_geral;
        }
        a->rank_pontos = m;
        a->ranking = 1; a->rank_pedir = 1; a->rank_estado = RANK_CARREGANDO;
        a->eventos |= EV_CLIQUE;
        return;
    }
    if (!(novo & C_A)) return;
    a->eventos |= EV_CLIQUE;
    if (a->lobby_sel == 0) { a->tela_saves = 1; a->save_sel = 0; }
    else if (a->lobby_sel == 1) { a->mapa = 1; a->mapa_sel = a->j.mundo; }
    else if (a->lobby_sel == 2) { a->pausa = 1; a->pausa_sel = 2; }
    else { a->gravar = 1; a->sair = 1; }
}

void app_passo(App *a, unsigned seg, unsigned novo, float dt)
{
    a->t += dt;
    g_idioma = a->j.idioma;
    a->eventos = 0;
    a->salvo_t -= dt;
    if (a->intro_t > 0) { abertura(a, novo, dt); return; }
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
        a->eventos = ev | (a->j.eventos & ~(unsigned)EV_CONQUISTA);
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
        if (a->aba == ABA_PODERES && a->sel[ABA_PODERES] >= (a->j.mundo == 2 ? NPODL : a->j.mundo ? NPODC : NPOD)) a->sel[ABA_PODERES] = a->rolagem[ABA_PODERES] = 0;
        if (a->aba == ABA_PODERES) {
            if (a->j.mundo == 2) jogo_comprar_podl(&a->j, a->sel[ABA_PODERES]);
            else if (a->j.mundo) jogo_comprar_podc(&a->j, a->sel[ABA_PODERES]);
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
        if (a->aba == ABA_PRESTIGIO && !jogo_barras_ganhas(&a->j)) a->j.eventos |= EV_NEGADO;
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
    } else a->segurar_x = 0;

    if ((novo & C_Y) && jogo_pegar_pepita(&a->j)) {
        char n[24], s[96];
        espalhar(a, (float)a->j.pepita_x, (float)a->j.pepita_y, 30, 1);
        if (a->j.ultima_pepita > 0) {
            formatar(a->j.ultima_pepita, n, sizeof n);
            snprintf(s, sizeof s, TR("Você ganhou %s de ouro", "Ganaste %s de oro"), n);
            avisar(a, TR("PEPITA!", "¡PEPITA!"), s);
        } else avisar(a, TR("FRENESI x7!", "¡FRENESÍ x7!"), TR("Produção e clique x7 por 20 segundos", "Producción y clic x7 por 20 segundos"));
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
        if (!a->j.magma_total) {
            avisar(a, TR("O VULCÃO DESPERTOU!", "¡EL VOLCÁN DESPERTÓ!"), TR("Aperte BACK para ir ao Mundo de Lava", "Pulsa BACK para ir al Mundo de Lava"));
            a->eventos |= EV_PRESTIGIO;
        }
    }
    if (a->eventos & EV_CONQUISTA)
        avisar(a, TR("CONQUISTA DESBLOQUEADA", "LOGRO DESBLOQUEADO"), NOME(CONQ[a->j.ultima_conquista]));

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

static void fundo(const App *a)
{
    for (int i = 0; i < 18; i++) {
        float k = i / 17.0f;
        uint32_t r = (uint32_t)(40 - 24 * k), g = (uint32_t)(24 - 14 * k), b = (uint32_t)(52 - 30 * k);
        if (a->j.mundo == 1) { r = (uint32_t)(14 - 8 * k); g = (uint32_t)(36 - 20 * k); b = (uint32_t)(62 - 34 * k); }
        if (a->j.mundo == 2) { r = (uint32_t)(64 - 40 * k); g = (uint32_t)(20 - 12 * k); b = (uint32_t)(14 - 9 * k); }
        ret(-80, i * 40.0f - (i == 0 ? 60 : 0), 1440, i == 0 ? 101 : i == 17 ? 100 : 41, 0xFF000000 | r << 16 | g << 8 | b);
    }
    for (int i = 0; i < 26; i++) {           /* pó de ouro subindo */
        float y = 760 - fmodf(a->t * (14 + i % 7 * 6) + i * 131, 800);
        float x = (float)((i * 193) % 1280) + sinf(a->t * 0.7f + i) * 18;
        float s = 3.0f + i % 4 * 2;
        spr(S_BOLA, x, y, s, s, a->j.mundo == 2 ? 0x70FF6020 : a->j.mundo ? 0x5080E8FF : 0x40FFD860);
    }
    fogo_fundo(a);
}

static void lado_moeda(const App *a)
{
    const Jogo *j = &a->j;
    char n[32], s[96];
    float tx = a->tremor > 0 ? sinf(a->t * 90) * 7 * a->tremor : 0;
    int frenesi = j->frenesi > 0;

    int cr = j->mundo == 1, lv = j->mundo == 2;
    spr(S_BRILHO, MX - 280, MY - 280, 560, 560, frenesi ? 0x80FF6A20 : lv ? 0x60FF4010 : cr ? 0x5040C8FF : 0x50FFB428);
    spr_rot(S_RAIOS, MX, MY, 520, a->t * 0.18f, frenesi ? 0x60FFB040 : lv ? 0x30FF6020 : cr ? 0x2C80E8FF : 0x2CFFD860);
    spr_rot(S_RAIOS, MX, MY, 430, -a->t * 0.27f, lv ? 0x20FFA040 : cr ? 0x1CB0F8FF : 0x1CFFF0B0);

    sombra(MX, 28, 24, 0xFFFFE590, 1, "GOLD CLICKER");
    double ps = lv ? jogo_lava_por_segundo(j) : cr ? jogo_cristal_por_segundo(j) : jogo_por_segundo(j);
    formatar(floor(lv ? j->magma : cr ? j->cristal : j->ouro), n, sizeof n);
    float px = 60;
    while (txt_larg(px, n) > 520) px -= 4;
    sombra(MX, 64, px, lv ? LAVA_TXT : cr ? CRISTAL_TXT : OURO_TXT, 1, n);
    formatar(ps, n, sizeof n);
    if (ps > 0 && ps < 10) {
        snprintf(n, sizeof n, "%.1f", ps);
        for (char *c = n; *c; c++) if (*c == '.') *c = ',';
    }
    if (lv) snprintf(s, sizeof s, TR("de lava  |  %s por segundo", "de lava  |  %s por segundo"), n);
    else if (cr) snprintf(s, sizeof s, TR("de cristal  |  %s por segundo", "de cristal  |  %s por segundo"), n);
    else snprintf(s, sizeof s, TR("de ouro  |  %s por segundo", "de oro  |  %s por segundo"), n);
    sombra(MX, 134, 20, CINZA, 1, s);
    formatar(lv ? jogo_lava_por_clique(j) : cr ? jogo_cristal_por_clique(j) : jogo_por_clique(j), n, sizeof n);
    snprintf(s, sizeof s, TR("+%s por clique", "+%s por clic"), n);
    sombra(MX, 160, 20, lv ? 0xFFFFC090 : cr ? 0xFFB8F6FF : 0xFFFFE590, 1, s);
    if (lv) {          /* barra da erupcao */
        caixa(150, 190, 300, 16, 8, 0xB0000000);
        if (j->calor > 0.02f) caixa(152, 192, 296 * j->calor, 12, 6, j->calor > 0.8f && fmodf(a->t, 0.3f) < 0.15f ? 0xFFFFE060 : 0xFFFF6A20);
        sombra(MX, 210, 15, 0xFFFFC090, 1, TR("ERUPÇÃO", "ERUPCIÓN"));
    }

    float lado = 330 * (1 - 0.07f * a->aperto) + sinf(a->t * 2.2f) * 4;
    spr(S_BOLA, MX - lado * 0.42f, MY + lado * 0.40f, lado * 0.84f, lado * 0.2f, 0x60000000);
    icone_mundo(j, a->t, MX - lado / 2 + tx, MY - lado / 2, lado, 1);

    for (int i = 0; i < NPART; i++) {
        const Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        if (p->tipo) spr(S_PEPITA, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->tam, alfa(0xFFFFFFFF, p->vida * 2.5f));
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

    if (j->pepita_viva > 0) {
        float x = (float)j->pepita_x, y = (float)j->pepita_y + sinf(a->t * 6) * 8;
        float v = j->pepita_viva < 2 && fmodf(a->t, 0.2f) < 0.1f ? 0.35f : 1.0f;
        spr(S_BRILHO, x - 90, y - 90, 180, 180, alfa(0xD0FFF0A0, v));
        spr(S_PEPITA, x - 48, y - 48, 96, 96, alfa(0xFFFFFFFF, v));
        botao(x - 50, y + 46, "Y", 0xFFC99A10, TR("Pegar!", "¡Atrapar!"), 0);
    }
}

static void linha(const App *a, float y, int sel, int icone, const char *nome, const char *desc, int apagado)
{
    caixa(614, y, 604, 68, 10, sel ? 0xFFF5B82E : 0x00000000);
    caixa(sel ? 617 : 614, y + (sel ? 3 : 0), sel ? 598 : 604, sel ? 62 : 68, 8, sel ? 0xFF48345A : 0x80322442);
    spr(S_ICONES + icone, 624, y + 6, 56, 56, apagado ? 0xFF50485C : (a->aba == ABA_GARIMPO || a->aba == ABA_PODERES) && a->j.mundo ? (a->j.mundo == 2 ? 0xFFFF9A70 : 0xFF8CE4FF) : 0xFFFFFFFF);
    txt(694, y + 9, 22, apagado ? 0xFF8A8298 : 0xFFFFFFFF, 0, nome);
    txt(694, y + 39, 17, CINZA, 0, desc);
}

static void preco(float y, double custo, int pode, int cristal)   /* cristal: 0 ouro, 1 cristal, 2 lava */
{
    char n[32];
    formatar(custo, n, sizeof n);
    float w = txt_larg(22, n);
    txt(1204, y, 22, pode ? (cristal == 2 ? LAVA_TXT : cristal ? CRISTAL_TXT : OURO_TXT) : 0xFFE0605A, 2, n);
    if (cristal == 2) rocha(0, 1204 - w - 28, y, 24, 1);
    else if (cristal) gema(0, 1204 - w - 28, y + 1, 24, 1);
    else spr(S_MOEDA, 1204 - w - 28, y + 2, 22, 22, 0xFFFFFFFF);
}

/* preco da compra em quantidade: o total do que o X compraria agora (ou o preco de 1, em vermelho) */
static void preco_lote(const App *a, float y, int mundo, int i)
{
    const Jogo *j = &a->j;
    double c;
    int q = jogo_lote(j, mundo, i, QTD_N[a->qtd], &c);
    if (!q) c = mundo == 2 ? jogo_custo_gerl(j, i) : mundo == 1 ? jogo_custo_gerc(j, i) : jogo_custo_gerador(j, i);
    preco(y + 9, c, q > 0, mundo);
    if (a->qtd && q > 0) {
        char o[16], s[16];
        snprintf(o, sizeof o, "x%d", mundo == 2 ? j->gerl[i] : mundo == 1 ? j->gerc[i] : j->ger[i]);
        snprintf(s, sizeof s, "+%d", q);
        txt(1204 - txt_larg(20, o) - 14, y + 38, 20, 0xFF70E070, 2, s);
    }
}

static void cofre(const App *a)
{
    const Jogo *j = &a->j;
    char s[128], n[32];
    sombra(916, 96, 34, OURO_TXT, 1, "COFRE REAL");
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
        linha(a, y, i == sel, NGER + (i ? 9 : 5), i ? TR("Eficiência", "Eficiencia") : TR("Tempo máximo", "Tiempo máximo"), s, 0);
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
        y += 38; formatar(ma, n, sizeof n);
        rocha(0, 738, y + 1, 28, 1);
        snprintf(s, sizeof s, TR("%s de lava", "%s de lava"), n);
        txt(780, y, 24, LAVA_TXT, 0, s);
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

static void painel(const App *a)
{
    const Jogo *j = &a->j;
    static const char *const abas_pt[NABAS] = { "Garimpo", "Poderes", "Conquistas", "Prestígio", "Offline", "Cofre" };
    static const char *const abas_es[NABAS] = { "Minería", "Poderes", "Logros", "Prestigio", "Offline", "Cofre" };
    const char *abas[NABAS];
    for (int i = 0; i < NABAS; i++) abas[i] = g_idioma ? abas_es[i] : abas_pt[i];
    if (j->mundo == 1) abas[ABA_GARIMPO] = TR("Cristais", "Cristales");
    if (j->mundo == 2) abas[ABA_GARIMPO] = TR("Lava", "Lava");
    char s[128], n[32];
    caixa(600, 24, 632, 636, 16, 0xD0160F20);
    for (int i = 0; i < NABAS; i++) {
        caixa(610 + i * 102, 36, 98, 40, 10, i == a->aba ? (j->mundo && i == ABA_GARIMPO ? (j->mundo == 2 ? 0xFFFF7A3C : 0xFF60E0FF) : 0xFFF5B82E) : 0xFF322442);
        txt(659 + i * 102, 47, txt_larg(16, abas[i]) > 92 ? 14 : 16, i == a->aba ? 0xFF2A1800 : 0xFFD8D0E4, 1, abas[i]);
    }
    mundo_atual = j->mundo;
    int n_lin = linhas(a->aba), r = a->rolagem[a->aba], sel = a->sel[a->aba];
    if (sel >= n_lin) sel = r = 0;
    if (a->aba == ABA_COFRE) {
        cofre(a);
    } else if (a->aba == ABA_OFFLINE) {
        offline(a, sel);
    } else if (a->aba != ABA_PRESTIGIO) {
        for (int k = 0; k < VISIVEIS && r + k < n_lin; k++) {
            int i = r + k;
            float y = 88 + k * 76.0f;
            if (a->aba == ABA_GARIMPO && j->mundo == 2) {
                int oculto = i > 0 && !j->gerl[i - 1] && !j->gerl[i] && j->magma_total < GERL[i].custo * 0.5;
                formatar(GERL[i].producao, n, sizeof n);
                if (GERL[i].producao < 1) snprintf(n, sizeof n, "0,2");
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GERL[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, i, oculto ? "???" : NOME(GERL[i]), oculto ? TR("Continue derretendo", "Sigue fundiendo") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->gerl[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 2, i);
            } else if (a->aba == ABA_GARIMPO && j->mundo) {
                int oculto = i > 0 && !j->gerc[i - 1] && !j->gerc[i] && j->cristal_total < GERC[i].custo * 0.5;
                formatar(GERC[i].producao, n, sizeof n);
                if (GERC[i].producao < 1) snprintf(n, sizeof n, "0,2");
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GERC[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, i, oculto ? "???" : NOME(GERC[i]), oculto ? TR("Continue lapidando", "Sigue tallando") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->gerc[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 1, i);
            } else if (a->aba == ABA_GARIMPO) {
                /* so aparece o nome depois que o anterior foi comprado */
                int oculto = i > 0 && !j->ger[i - 1] && !j->ger[i] && j->total_run < GER[i].custo * 0.5;
                formatar(GER[i].producao, n, sizeof n);
                if (GER[i].producao < 1) snprintf(n, sizeof n, "0,2");
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GER[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, i, oculto ? "???" : NOME(GER[i]), oculto ? TR("Continue garimpando", "Sigue minando") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->ger[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco_lote(a, y, 0, i);
            } else if (a->aba == ABA_PODERES && j->mundo == 2) {
                static const int il[NPODL] = { 1, 5, 9, 7, 4, 11 };
                linha(a, y, i == sel, NGER + il[i], NOME(PODL[i]), DESC(PODL[i]), 0);
                if (j->podl[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, PODL[i].custo, j->magma >= PODL[i].custo, 2);
            } else if (a->aba == ABA_PODERES && j->mundo) {
                static const int ic[NPODC] = { 0, 2, 3, 9, 10, 11 };
                linha(a, y, i == sel, NGER + ic[i], NOME(PODC[i]), DESC(PODC[i]), 0);
                if (j->podc[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, PODC[i].custo, j->cristal >= PODC[i].custo, 1);
            } else if (a->aba == ABA_PODERES) {
                linha(a, y, i == sel, NGER + i, NOME(POD[i]), DESC(POD[i]), 0);
                if (j->pod[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, POD[i].custo, j->ouro >= POD[i].custo, 0);
            } else {
                linha(a, y, i == sel, 20, NOME(CONQ[i]), DESC(CONQ[i]), !j->conq[i]);
                txt(1204, y + 22, 20, j->conq[i] ? 0xFF70E070 : 0xFF706880, 2, j->conq[i] ? "+1%" : "---");
            }
        }
        if (n_lin > VISIVEIS) {           /* barra de rolagem */
            ret(1222, 88, 4, 524, 0x40FFFFFF);
            ret(1222, 88 + 524.0f * r / n_lin, 4, 524.0f * VISIVEIS / n_lin, 0xFFF5B82E);
        }
        if (a->aba == ABA_CONQUISTAS) {
            int q = 0;
            for (int i = 0; i < NCONQ; i++) q += j->conq[i];
            snprintf(s, sizeof s, TR("%d de %d conquistas: +%d%% em todo o ouro", "%d de %d logros: +%d%% en todo el oro"), q, NCONQ, q);
        } else if (a->aba == ABA_GARIMPO && j->mundo == 2) {
            snprintf(s, sizeof s, TR("Bônus no cristal: x%.2f  (+2%% por máquina de lava)", "Bono al cristal: x%.2f  (+2%% por máquina de lava)"), jogo_bonus_lava(j));
        } else if (a->aba == ABA_GARIMPO && j->mundo) {
            snprintf(s, sizeof s, TR("Bônus no ouro: x%.2f  (+2%% por máquina de cristal)", "Bono al oro: x%.2f  (+2%% por máquina de cristal)"), jogo_bonus_cristal(j));
            if (!jogo_lava_aberto(j)) {
                char m[32];
                formatar(j->cristal_total, n, sizeof n);
                formatar(LAVA_ABRE, m, sizeof m);
                snprintf(s, sizeof s, TR("Vulcão: %d%%  (%s de %s de cristal)", "Volcán: %d%%  (%s de %s de cristal)"), (int)(100 * j->cristal_total / LAVA_ABRE), n, m);
            }
        } else if (a->aba == ABA_GARIMPO)
            snprintf(s, sizeof s, "%s", TR("Com 25, 50, 100 e 200 unidades a produção dobra", "Con 25, 50, 100 y 200 unidades la producción se duplica"));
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

/* mapa dos mundos: pergaminho com as medalhas; mundo trancado fica escuro com "???" e uma mensagem explica como abrir */
static void tela_mapa(const App *a)
{
    static const float CX[3] = { 343, 837, 1340 };     /* medidas na arte original (1672 x 941) */
    static const float PX[3] = { 150, 656, 1164 };
    static const int ICO[2][3] = { { S_MAPA_OURO, S_MAPA_CRISTAL_X, S_MAPA_LAVA_X }, { S_MAPA_OURO, S_MAPA_CRISTAL, S_MAPA_LAVA } };
    static const int PLA[2][3] = { { S_MAPA_PLACA1, S_MAPA_PLACA2_X, S_MAPA_PLACA3_X }, { S_MAPA_PLACA1, S_MAPA_PLACA2, S_MAPA_PLACA3 } };
    static const uint32_t BRI[3] = { 0xFFFFC040, 0xFFA878FF, 0xFFFF6A20 };
    const float S = 1280.0f / 1672.0f, K = S / 0.70f;  /* as artes ficam guardadas a 70% */
    const Jogo *j = &a->j;
    char l1[96], l2[160], n1[32], n2[32];

    spr(S_MAPA_FUNDO, 0, 0, 1280, 720, 0xFFFFFFFF);
    txt(642, 52, 34, 0x70FFE8B0, 1, TR("MAPA DOS MUNDOS", "MAPA DE MUNDOS"));
    txt(640, 50, 34, 0xFF3A1E08, 1, TR("MAPA DOS MUNDOS", "MAPA DE MUNDOS"));

    for (int i = 0; i < 3; i++) {
        int livre = jogo_mundo_aberto(j, i), sel = i == a->mapa_sel;
        float pulso = 0.5f + 0.5f * sinf(a->t * 4);
        const Sprite *si = &SPR[ICO[livre][i]];
        float w = si->w * K, h = si->h * K, cx = CX[i] * S, cy = 456 * S;
        float esc = sel ? 1.06f + 0.02f * pulso : 1.0f;
        float flut = sel ? -4 * sinf(a->t * 3) : 0;
        float treme = sel && a->mapa_neg > 0 ? sinf(a->t * 70) * 8 * a->mapa_neg / 0.4f : 0;
        uint32_t tinta = sel ? 0xFFFFFFFF : 0xFFC4C4C4;
        if (sel && a->mapa_neg > 0) tinta = 0xFFFF9090;
        if (sel) {                                    /* brilho atras da medalha escolhida */
            float g = w * 1.5f;
            spr(S_BRILHO, cx - g / 2, cy - g / 2 + flut, g, g, alfa(livre ? BRI[i] : 0xFFFFFFFF, livre ? 0.55f + 0.3f * pulso : 0.22f));
        }
        spr(ICO[livre][i], cx - w * esc / 2 + treme, cy - h * esc / 2 + flut, w * esc, h * esc, tinta);
        const Sprite *sp = &SPR[PLA[livre][i]];
        spr(PLA[livre][i], PX[i] * S + treme * 0.5f, 590 * S, sp->w * K, sp->h * K, sel ? 0xFFFFFFFF : 0xFFC4C4C4);
    }

    /* mensagem do mundo escolhido */
    int m = a->mapa_sel, livre = jogo_mundo_aberto(j, m);
    uint32_t cor1 = 0xFFFFD23C;
    if (livre) {
        static const char *const pt[3] = { "MUNDO 1 - OURO", "MUNDO 2 - CRISTAL", "MUNDO 3 - LAVA" };
        static const char *const es[3] = { "MUNDO 1 - ORO", "MUNDO 2 - CRISTAL", "MUNDO 3 - LAVA" };
        snprintf(l1, sizeof l1, "%s", TR(pt[m], es[m]));
        snprintf(l2, sizeof l2, "%s", m == j->mundo ? TR("Você está aqui", "Estás aquí") : TR("Aperte A para ir até este mundo", "Pulsa A para ir a este mundo"));
    } else {
        cor1 = 0xFFFF8A70;
        snprintf(l1, sizeof l1, TR("MUNDO %d TRANCADO", "MUNDO %d CERRADO"), m + 1);
        if (m == 1) {
            unsigned tem = j->prestigios > PRESTIGIOS_COFRE ? PRESTIGIOS_COFRE : j->prestigios;
            snprintf(l2, sizeof l2, TR("Faça %d prestígios para liberar  (%u/%d)", "Haz %d prestigios para desbloquear  (%u/%d)"),
                     PRESTIGIOS_COFRE, tem, PRESTIGIOS_COFRE);
        } else if (!jogo_cristal_aberto(j)) {
            snprintf(l2, sizeof l2, "%s", TR("Libere o Mundo 2 primeiro", "Desbloquea primero el Mundo 2"));
        } else {
            formatar(j->cristal_total, n1, sizeof n1);
            formatar(LAVA_ABRE, n2, sizeof n2);
            snprintf(l2, sizeof l2, TR("Junte %s de cristal no total para liberar  (%s)", "Reúne %s de cristal en total para desbloquear  (%s)"), n2, n1);
        }
    }
    caixa(170, 546, 940, 66, 18, 0xE02A1808);
    caixa(174, 550, 932, 58, 15, 0xFF3A2410);
    txt(640, 553, 25, cor1, 1, l1);
    txt(640, 582, 19, 0xFFF4E8D0, 1, l2);

    caixa(300, 622, 680, 40, 14, 0xD02A1808);
    float x = 322;
    botao(x, 628, "< >", 0xFF6A6478, TR("Escolher", "Elegir"), &x);
    botao(x, 628, "A", 0xFF3C9A3C, TR("Ir para o mundo", "Ir al mundo"), &x);
    botao(x, 628, "B", 0xFF6A6478, TR("Fechar", "Cerrar"), &x);
}

static void tela_pausa(const App *a)
{
    const Jogo *j = &a->j;
    char s[96], n[32];
    ret(-80, -60, 1440, 840, 0xC0000000);
    caixa(390, 90, 500, 540, 20, 0xFF221832);
    sombra(640, 116, 44, OURO_TXT, 1, TR("PAUSA", "PAUSA"));
    const char *mundo = TR("Mapa dos mundos", "Mapa de mundos");
    const char *op[8] = {
        TR("Continuar", "Continuar"),
        TR("Salvar agora", "Guardar ahora"),
        j->efeitos ? TR("Sons: ligados", "Sonido: activado") : TR("Sons: desligados", "Sonido: desactivado"),
        j->musica ? TR("Música: ligada", "Música: activada") : TR("Música: desligada", "Música: desactivada"),
        j->vibracao ? TR("Vibração: ligada", "Vibración: activada") : TR("Vibração: desligada", "Vibración: desactivada"),
        mundo,
        TR("Idioma: Português", "Idioma: Español"),
        TR("Salvar e sair", "Guardar y salir") };
    for (int i = 0; i < 8; i++) {
        caixa(430, 168 + i * 37.0f, 420, 32, 11, i == a->pausa_sel ? 0xFFF5B82E : 0xFF3A2A4E);
        txt(640, 172 + i * 37.0f, 21, i == a->pausa_sel ? 0xFF2A1800 : 0xFFFFFFFF, 1, op[i]);
    }
    formatar(j->total_geral, n, sizeof n);
    snprintf(s, sizeof s, TR("Ouro total: %s", "Oro total: %s"), n);
    txt(640, 474, 18, CINZA, 1, s);
    formatar(j->cliques, n, sizeof n);
    snprintf(s, sizeof s, TR("Cliques: %s", "Clics: %s"), n);
    txt(640, 497, 18, CINZA, 1, s);
    snprintf(s, sizeof s, TR("Pepitas: %d   Prestígios: %u", "Pepitas: %d   Prestigios: %u"), (int)j->pepitas, (unsigned)j->prestigios);
    txt(640, 520, 18, CINZA, 1, s);
    int seg = (int)j->segundos;
    snprintf(s, sizeof s, TR("Tempo de jogo: %dh %02dmin", "Tiempo de juego: %dh %02dmin"), seg / 3600, seg / 60 % 60);
    txt(640, 543, 18, CINZA, 1, s);
    float x = 508;
    botao(x, 584, "A", 0xFF3C9A3C, TR("Escolher", "Elegir"), &x);
    botao(x, 584, "B", 0xFFC0392B, TR("Voltar", "Volver"), &x);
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
        spr(S_BRILHO, 240, -40, 800, 800, alfa(0x80FFB428, k * sai));
        spr_rot(S_RAIOS, 640, 360, 900, a->t * 0.3f, alfa(0x50FFD860, k * sai));
        txt(640, 220, 30, alfa(CINZA, k * sai), 1, TR("CRÉDITOS", "CRÉDITOS"));
        float px = 150 * pulo + 1;
        sombra(640, 360 - px * 0.6f, px, alfa(OURO_TXT, sai), 1, "redzin");
        sombra(640, 500, 28, alfa(0xFFFFFFFF, k * sai), 1, "GOLD CLICKER");
        if (d < 0.5f) ret(-80, -60, 1440, 840, alfa(0xFFFFFFFF, 1 - d / 0.5f));    /* clarao */
    }
}


/* mundo mais evoluido do save: o ultimo mundo aberto (ouro < cristal < lava) */
static int mundo_mais_evoluido(const Jogo *j)
{
    int m = 0;
    for (int i = 1; i < 3; i++) if (jogo_mundo_aberto(j, i)) m = i;
    return m;
}

static void tela_saves(const App *a)
{
    /* arte: a imagem do menu (arte/mapa_saves_*.png), sem distorcer; so o texto de tempo/dinheiro e desenhado aqui */
    static const int barra[3] = { S_MAPA_SAVES_BARRA_OURO, S_MAPA_SAVES_BARRA_CRISTAL, S_MAPA_SAVES_BARRA_LAVA };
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
        int sel = i == a->save_sel;
        float t = (float)topo[i];
        float bx = 268 * K, by = (t - 4) * K;
        const Sprite *sb = &SPR[barra[mundo]], *st = &SPR[titulo[i]], *sm = &SPR[mundo_img[mundo]];
        if (sel) spr(S_BRILHO, bx - 30, by - 22, sb->w + 60, sb->h + 44, alfa(0xFFFFC040, 0.35f + 0.25f * pulso));
        spr(barra[mundo], bx, by, sb->w, sb->h, sel ? 0xFFFFFFFF : 0xFFA8A8A8);
        spr(titulo[i], 940 * K, (t + 14) * K, st->w, st->h, sel ? 0xFFFFFFFF : 0xFFBBBBBB);
        spr(mundo_img[mundo], 900 * K, (t + 76) * K, sm->w, sm->h, sel ? 0xFFFFFFFF : 0xFFBBBBBB);
        char linha[96], din[32];
        if (existe) {
            double valor = mundo == 2 ? j->magma : mundo == 1 ? j->cristal : j->ouro;
            const char *moeda = mundo == 2 ? "Lava" : mundo == 1 ? TR("Cristal", "Cristal") : TR("Ouro", "Oro");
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

static void tela_ranking(const App *a)
{
    char s[128], n[32];
    float pulso = 0.5f + 0.5f * sinf(a->t * 3);
    ret(0, 0, 1280, 720, 0xC0080410);
    caixa(240, 50, 800, 620, 24, 0xF02A1C3C);
    sombra(640, 74, 44, OURO_TXT, 1, TR("Ranking Mundial", "Ranking Mundial"));
    txt(640, 128, 18, 0xFFC8BCAC, 1, TR("Quem tem mais ouro no mundo todo", "Quien tiene más oro en todo el mundo"));
    if (a->rank_estado == RANK_CARREGANDO) {
        spr_rot(S_RAIOS, 640, 360, 160, a->t * 2, 0x60FFD860);
        txt(640, 345, 24, 0xFFFFFFFF, 1, TR("Conectando...", "Conectando..."));
    } else if (a->rank_estado == RANK_SEM_CHAVE) {
        txt(640, 320, 22, 0xFFFFB0A0, 1, TR("Ranking ainda não configurado.", "Ranking aún no configurado."));
        txt(640, 356, 18, 0xFFE8E4F0, 1, TR("Coloque as chaves do dreamlo em rede_config.h", "Pon las claves de dreamlo en rede_config.h"));
    } else if (a->rank_estado == RANK_ERRO) {
        txt(640, 320, 22, 0xFFFFB0A0, 1, TR("Sem conexão com o servidor.", "Sin conexión con el servidor."));
        txt(640, 356, 18, 0xFFE8E4F0, 1, TR("Verifique o cabo/Wi-Fi e aperte Y.", "Revisa el cable/Wi-Fi y pulsa Y."));
    } else if (a->rank_n == 0) {
        txt(640, 340, 22, 0xFFFFFFFF, 1, TR("Ninguém no ranking ainda. Seja o primeiro!", "Nadie en el ranking todavía. Sé el primero!"));
    } else {
        static const uint32_t COR[3] = { 0xFFFFD23C, 0xFFD8E0E8, 0xFFE09A5A };
        for (int i = 0; i < a->rank_n && i < RANK_MAX; i++) {
            float y = 168 + i * 44;
            int eu = a->rank_eu[0] && strcmp(a->rank[i].nome, a->rank_eu) == 0;
            if (eu) caixa(270, y - 4, 740, 40, 12, alfa(0xFF3C6A3C, 0.6f + 0.3f * pulso));
            else if (i % 2 == 0) caixa(270, y - 4, 740, 40, 12, 0x30FFFFFF);
            uint32_t c = i < 3 ? COR[i] : 0xFFF4E8D0;
            if (i == 0) spr(S_MOEDA, 282, y - 2, 34, 34, 0xFFFFFFFF);
            snprintf(s, sizeof s, "%d.", i + 1);
            txt(350, y, 26, c, 2, s);
            txt(366, y, 26, c, 0, a->rank[i].nome);
            formatar(a->rank[i].pontos, n, sizeof n);
            txt(990, y, 26, c, 2, n);
        }
    }
    if (a->rank_eu[0]) snprintf(s, sizeof s, TR("Você: %s", "Tú: %s"), a->rank_eu);
    else snprintf(s, sizeof s, "%s", TR("Entre num perfil do Xbox para aparecer", "Inicia sesión en un perfil para aparecer"));
    txt(640, 612, 17, 0xFFC8BCAC, 1, s);
    float x = 500;
    botao(x, 636, "Y", 0xFFC99A10, TR("Atualizar", "Actualizar"), &x);
    botao(x, 636, "B", 0xFFB84040, TR("Voltar", "Volver"), &x);
}

static void tela_lobby(const App *a)
{
    const Jogo *j = &a->j;
    char s[96], n[32];
    float t = a->t, pulso = 0.5f + 0.5f * sinf(t * 2.5f);
    /* a arte do lobby (arte/mapa_lobby_fundo.png) ja traz titulo, moeda, botoes e dicas */
    static const float BY[4][2] = { { 302, 375 }, { 392, 459 }, { 472, 540 }, { 552, 620 } };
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
    if (sel >= 0 && sel < 4) {
        float y0 = BY[sel][0], h = BY[sel][1] - BY[sel][0], cy = y0 + h / 2;
        spr(S_BRILHO, BX0 - 40, y0 - 34, BX1 - BX0 + 80, h + 68, alfa(0xFFFFC040, 0.30f + 0.22f * pulso));
        float b = 6 * pulso;
        spr(S_MOEDA, BX0 - 52 - b, cy - 19, 38, 38, 0xFFFFFFFF);
        spr(S_MOEDA, BX1 + 14 + b, cy - 19, 38, 38, 0xFFFFFFFF);
    }
    formatar(j->total_geral, n, sizeof n);
    snprintf(s, sizeof s, TR("Ouro total: %s   Prestígios: %u", "Oro total: %s   Prestigios: %u"), n, (unsigned)j->prestigios);
    txt(902, 632, 17, 0xE0F4E8D0, 1, s);
    botao(1010, 24, "Y", 0xFFC99A10, TR("Ranking", "Ranking"), 0);
}

void app_desenhar(const App *a)
{
    g_idioma = a->j.idioma;
    fundo(a);
    if (a->intro_t > 0) { tela_creditos(a); return; }
    if (a->lobby) {
        if (a->tela_saves) tela_saves(a);
        else if (a->mapa) tela_mapa(a);
        else tela_lobby(a);
        if (a->ranking) tela_ranking(a);
        if (a->pausa) tela_pausa(a);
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
    if (a->pausa) tela_pausa(a);
    if (a->volta) tela_volta(a);
    if (a->salvo_t > 0) {                      /* por cima de tudo, no canto */
        float al = a->salvo_t > 0.4f ? 1 : a->salvo_t / 0.4f;
        caixa(1020, 668, 212, 36, 12, alfa(a->salvo_ok ? 0xF0245A30 : 0xF08A2A20, al));
        txt(1126, 676, 19, alfa(0xFFFFFFFF, al), 1, a->salvo_ok ? TR("Jogo salvo", "Partida guardada") : TR("Erro ao salvar", "Error al guardar"));
    }
}
