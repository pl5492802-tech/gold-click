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

void app_carregado(App *a)
{
    avisar(a, TR("JOGO CARREGADO", "PARTIDA CARGADA"), TR("Continuando de onde você parou", "Continuando desde donde lo dejaste"));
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

static int linhas(int aba)
{
    return aba == ABA_GARIMPO ? NGER : aba == ABA_PODERES ? NPOD : aba == ABA_CONQUISTAS ? NCONQ : 1;
}

static void mover(App *a, int d)
{
    int n = linhas(a->aba), *s = &a->sel[a->aba], *r = &a->rolagem[a->aba];
    *s = (*s + d + n) % n;
    if (*s < *r) *r = *s;
    if (*s >= *r + VISIVEIS) *r = *s - VISIVEIS + 1;
}

static void pausa(App *a, unsigned novo)
{
    if (novo & (C_START | C_B)) { a->pausa = 0; a->gravar = 1; return; }
    if (novo & C_CIMA) a->pausa_sel = (a->pausa_sel + 5) % 6;
    if (novo & C_BAIXO) a->pausa_sel = (a->pausa_sel + 1) % 6;
    if (!(novo & C_A)) return;
    if (a->pausa_sel == 0) a->pausa = 0;
    else if (a->pausa_sel == 1) { }               /* salvar agora: so o pedido abaixo */
    else if (a->pausa_sel == 2) a->j.efeitos ^= 1;
    else if (a->pausa_sel == 3) a->j.vibracao ^= 1;
    else if (a->pausa_sel == 4) { a->j.idioma ^= 1; g_idioma = a->j.idioma; }
    else a->sair = 1;
    a->gravar = 1;
}

static void animar(App *a, float dt)
{
    a->aperto -= dt * 7; if (a->aperto < 0) a->aperto = 0;
    a->tremor -= dt * 4; if (a->tremor < 0) a->tremor = 0;
    a->aviso_t -= dt;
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

void app_passo(App *a, unsigned seg, unsigned novo, float dt)
{
    a->t += dt;
    g_idioma = a->j.idioma;
    a->eventos = 0;
    a->salvo_t -= dt;
    if (a->intro_t > 0) { abertura(a, novo, dt); return; }
    if (a->pausa) { pausa(a, novo); return; }
    if (novo & C_START) { a->pausa = 1; a->pausa_sel = 0; a->gravar = 1; return; }

    if (novo & C_A) clicar(a);
    if (novo & C_RT) clicar(a);
    if (a->j.pod[P_AUTO] && (seg & C_A)) {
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
        if (a->aba == ABA_GARIMPO) jogo_comprar_gerador(&a->j, a->sel[ABA_GARIMPO]);
        if (a->aba == ABA_PODERES) jogo_comprar_poder(&a->j, a->sel[ABA_PODERES]);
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
            if (a->j.prestigios == PRESTIGIOS_COFRE) avisar(a, TR("COFRE REAL LIBERADO!", "¡COFRE REAL DESBLOQUEADO!"), TR("Veja a nova aba Cofre", "Mira la nueva pestaña Cofre"));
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

static void fundo(const App *a)
{
    for (int i = 0; i < 18; i++) {
        float k = i / 17.0f;
        uint32_t r = (uint32_t)(40 - 24 * k), g = (uint32_t)(24 - 14 * k), b = (uint32_t)(52 - 30 * k);
        ret(-80, i * 40.0f - (i == 0 ? 60 : 0), 1440, i == 0 ? 101 : i == 17 ? 100 : 41, 0xFF000000 | r << 16 | g << 8 | b);
    }
    for (int i = 0; i < 26; i++) {           /* pó de ouro subindo */
        float y = 760 - fmodf(a->t * (14 + i % 7 * 6) + i * 131, 800);
        float x = (float)((i * 193) % 1280) + sinf(a->t * 0.7f + i) * 18;
        float s = 3.0f + i % 4 * 2;
        spr(S_BOLA, x, y, s, s, 0x40FFD860);
    }
}

static void lado_moeda(const App *a)
{
    const Jogo *j = &a->j;
    char n[32], s[96];
    float tx = a->tremor > 0 ? sinf(a->t * 90) * 7 * a->tremor : 0;
    int frenesi = j->frenesi > 0;

    spr(S_BRILHO, MX - 280, MY - 280, 560, 560, frenesi ? 0x80FF6A20 : 0x50FFB428);
    spr_rot(S_RAIOS, MX, MY, 520, a->t * 0.18f, frenesi ? 0x60FFB040 : 0x2CFFD860);
    spr_rot(S_RAIOS, MX, MY, 430, -a->t * 0.27f, 0x1CFFF0B0);

    sombra(MX, 28, 24, 0xFFFFE590, 1, "GOLD CLICKER");
    formatar(floor(j->ouro), n, sizeof n);
    float px = 60;
    while (txt_larg(px, n) > 520) px -= 4;
    sombra(MX, 64, px, OURO_TXT, 1, n);
    formatar(jogo_por_segundo(j), n, sizeof n);
    if (jogo_por_segundo(j) > 0 && jogo_por_segundo(j) < 10) {
        snprintf(n, sizeof n, "%.1f", jogo_por_segundo(j));
        for (char *c = n; *c; c++) if (*c == '.') *c = ',';
    }
    snprintf(s, sizeof s, TR("de ouro  |  %s por segundo", "de oro  |  %s por segundo"), n);
    sombra(MX, 134, 20, CINZA, 1, s);
    formatar(jogo_por_clique(j), n, sizeof n);
    snprintf(s, sizeof s, TR("+%s por clique", "+%s por clic"), n);
    sombra(MX, 160, 20, 0xFFFFE590, 1, s);

    float lado = 330 * (1 - 0.07f * a->aperto) + sinf(a->t * 2.2f) * 4;
    spr(S_BOLA, MX - lado * 0.42f, MY + lado * 0.40f, lado * 0.84f, lado * 0.2f, 0x60000000);
    moeda(j->macicas, a->t, MX - lado / 2 + tx, MY - lado / 2, lado, 1);

    for (int i = 0; i < NPART; i++) {
        const Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        if (p->tipo) spr(S_PEPITA, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->tam, alfa(0xFFFFFFFF, p->vida * 2.5f));
        else moeda(j->macicas, a->t, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->vida * 2.5f);
    }
    for (int i = 0; i < NFLUT; i++) {
        const Flut *f = &a->flut[i];
        if (f->vida <= 0) continue;
        sombra(f->x, f->y, f->crit ? 46 : 28, alfa(f->crit ? 0xFFFF8A30 : 0xFFFFFFFF, f->vida * 2), 1, f->s);
    }

    caixa(110, 604, 380, 22, 11, 0xB0000000);
    if (j->combo > 0.02f)
        caixa(113, 607, 374 * j->combo, 16, 8, j->combo > 0.85f ? 0xFFFF6A30 : 0xFFF5B82E);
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
    spr(S_ICONES + icone, 624, y + 6, 56, 56, apagado ? 0xFF50485C : 0xFFFFFFFF);
    txt(694, y + 9, 22, apagado ? 0xFF8A8298 : 0xFFFFFFFF, 0, nome);
    txt(694, y + 39, 17, CINZA, 0, desc);
    (void)a;
}

static void preco(float y, double custo, int pode)
{
    char n[32];
    formatar(custo, n, sizeof n);
    float w = txt_larg(22, n);
    txt(1204, y, 22, pode ? OURO_TXT : 0xFFE0605A, 2, n);
    spr(S_MOEDA, 1204 - w - 28, y + 2, 22, 22, 0xFFFFFFFF);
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

static void painel(const App *a)
{
    const Jogo *j = &a->j;
    static const char *const abas_pt[NABAS] = { "Garimpo", "Poderes", "Conquistas", "Prestígio", "Cofre" };
    static const char *const abas_es[NABAS] = { "Minería", "Poderes", "Logros", "Prestigio", "Cofre" };
    const char *const *abas = g_idioma ? abas_es : abas_pt;
    char s[128], n[32];
    caixa(600, 24, 632, 636, 16, 0xD0160F20);
    for (int i = 0; i < NABAS; i++) {
        caixa(612 + i * 122, 36, 118, 40, 10, i == a->aba ? 0xFFF5B82E : 0xFF322442);
        txt(671 + i * 122, 46, 17, i == a->aba ? 0xFF2A1800 : 0xFFD8D0E4, 1, abas[i]);
    }
    int n_lin = linhas(a->aba), r = a->rolagem[a->aba], sel = a->sel[a->aba];
    if (a->aba == ABA_COFRE) {
        cofre(a);
    } else if (a->aba != ABA_PRESTIGIO) {
        for (int k = 0; k < VISIVEIS && r + k < n_lin; k++) {
            int i = r + k;
            float y = 88 + k * 76.0f;
            if (a->aba == ABA_GARIMPO) {
                /* so aparece o nome depois que o anterior foi comprado */
                int oculto = i > 0 && !j->ger[i - 1] && !j->ger[i] && j->total_run < GER[i].custo * 0.5;
                double c = jogo_custo_gerador(j, i);
                formatar(GER[i].producao, n, sizeof n);
                if (GER[i].producao < 1) snprintf(n, sizeof n, "0,2");
                snprintf(s, sizeof s, TR("+%s/s cada  -  %s", "+%s/s c/u  -  %s"), n, DESC(GER[i]));
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, TR("+%s/s cada", "+%s/s c/u"), n);
                linha(a, y, i == sel, i, oculto ? "???" : NOME(GER[i]), oculto ? TR("Continue garimpando", "Sigue minando") : s, oculto);
                snprintf(s, sizeof s, "x%d", j->ger[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco(y + 9, c, j->ouro >= c);
            } else if (a->aba == ABA_PODERES) {
                linha(a, y, i == sel, NGER + i, NOME(POD[i]), DESC(POD[i]), 0);
                if (j->pod[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, TR("ATIVO", "ACTIVO"));
                else preco(y + 9, POD[i].custo, j->ouro >= POD[i].custo);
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
        } else if (a->aba == ABA_GARIMPO)
            snprintf(s, sizeof s, "%s", TR("Com 25, 50, 100 e 200 unidades a produção dobra", "Con 25, 50, 100 y 200 unidades la producción se duplica"));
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

static void tela_pausa(const App *a)
{
    const Jogo *j = &a->j;
    char s[96], n[32];
    ret(-80, -60, 1440, 840, 0xC0000000);
    caixa(390, 90, 500, 540, 20, 0xFF221832);
    sombra(640, 116, 44, OURO_TXT, 1, TR("PAUSA", "PAUSA"));
    const char *op[6] = {
        TR("Continuar", "Continuar"),
        TR("Salvar agora", "Guardar ahora"),
        j->efeitos ? TR("Sons: ligados", "Sonido: activado") : TR("Sons: desligados", "Sonido: desactivado"),
        j->vibracao ? TR("Vibração: ligada", "Vibración: activada") : TR("Vibração: desligada", "Vibración: desactivada"),
        TR("Idioma: Português", "Idioma: Español"),
        TR("Salvar e sair", "Guardar y salir") };
    for (int i = 0; i < 6; i++) {
        caixa(430, 172 + i * 48.0f, 420, 42, 12, i == a->pausa_sel ? 0xFFF5B82E : 0xFF3A2A4E);
        txt(640, 180 + i * 48.0f, 23, i == a->pausa_sel ? 0xFF2A1800 : 0xFFFFFFFF, 1, op[i]);
    }
    formatar(j->total_geral, n, sizeof n);
    snprintf(s, sizeof s, TR("Ouro total: %s", "Oro total: %s"), n);
    txt(640, 466, 20, CINZA, 1, s);
    formatar(j->cliques, n, sizeof n);
    snprintf(s, sizeof s, TR("Cliques: %s", "Clics: %s"), n);
    txt(640, 492, 20, CINZA, 1, s);
    snprintf(s, sizeof s, TR("Pepitas: %d   Prestígios: %u", "Pepitas: %d   Prestigios: %u"), (int)j->pepitas, (unsigned)j->prestigios);
    txt(640, 518, 20, CINZA, 1, s);
    int seg = (int)j->segundos;
    snprintf(s, sizeof s, TR("Tempo de jogo: %dh %02dmin", "Tiempo de juego: %dh %02dmin"), seg / 3600, seg / 60 % 60);
    txt(640, 544, 20, CINZA, 1, s);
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

void app_desenhar(const App *a)
{
    g_idioma = a->j.idioma;
    fundo(a);
    if (a->intro_t > 0) { tela_creditos(a); return; }
    lado_moeda(a);
    painel(a);
    float x = 56;
    botao(x, 672, "A", 0xFF3C9A3C, "", 0);
    botao(x + 36, 672, "RT", 0xFF6A6478, TR("Clicar", "Clic"), &x);
    botao(x, 672, "X", 0xFF2F6FD0, TR("Comprar", "Comprar"), &x);
    botao(x, 672, "Y", 0xFFC99A10, "Pepita", &x);
    botao(x, 672, "LB", 0xFF6A6478, "", 0);
    botao(x + 46, 672, "RB", 0xFF6A6478, TR("Abas", "Pestañas"), &x);
    botao(x, 672, "START", 0xFF6A6478, TR("Pausa", "Pausa"), &x);
    if (a->aviso_t > 0) {
        float al = a->aviso_t > 0.4f ? 1 : a->aviso_t / 0.4f;
        caixa(70, 190, 460, 76, 14, alfa(0xF02A1C3C, al));
        txt(300, 200, 24, alfa(OURO_TXT, al), 1, a->aviso);
        txt(300, 234, 18, alfa(0xFFFFFFFF, al), 1, a->aviso2);
    }
    if (a->pausa) tela_pausa(a);
    if (a->salvo_t > 0) {                      /* por cima de tudo, no canto */
        float al = a->salvo_t > 0.4f ? 1 : a->salvo_t / 0.4f;
        caixa(1020, 668, 212, 36, 12, alfa(a->salvo_ok ? 0xF0245A30 : 0xF08A2A20, al));
        txt(1126, 676, 19, alfa(0xFFFFFFFF, al), 1, a->salvo_ok ? TR("Jogo salvo", "Partida guardada") : TR("Erro ao salvar", "Error al guardar"));
    }
}
