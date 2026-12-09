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

static float acaso(App *a)
{
    uint32_t x = (uint32_t)(a->ipart * 2654435761u) ^ (uint32_t)(a->j.cliques * 7919) ^ (uint32_t)(a->t * 100000);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return (float)(x % 1000) / 1000.0f;
}

void app_iniciar(App *a, uint32_t semente)
{
    memset(a, 0, sizeof *a);
    jogo_novo(&a->j, semente);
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
    if (novo & C_CIMA) a->pausa_sel = (a->pausa_sel + 3) % 4;
    if (novo & C_BAIXO) a->pausa_sel = (a->pausa_sel + 1) % 4;
    if (!(novo & C_A)) return;
    if (a->pausa_sel == 0) a->pausa = 0;
    else if (a->pausa_sel == 1) a->j.efeitos ^= 1;
    else if (a->pausa_sel == 2) a->j.vibracao ^= 1;
    else a->sair = 1;
    a->gravar = 1;
}

void app_passo(App *a, unsigned seg, unsigned novo, float dt)
{
    a->t += dt;
    a->eventos = 0;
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
        if (a->aba == ABA_PRESTIGIO && !jogo_barras_ganhas(&a->j)) a->j.eventos |= EV_NEGADO;
    }
    if (a->aba == ABA_PRESTIGIO && (seg & C_X) && jogo_barras_ganhas(&a->j)) {
        if ((a->segurar_x += dt) >= 2.0f) {
            jogo_prestigiar(&a->j);
            a->segurar_x = -1000;   /* so de novo depois de soltar */
            a->gravar = 1;
            avisar(a, "PRESTÍGIO!", "Suas barras de ouro aumentam tudo");
            espalhar(a, MX, MY, 60, 0);
        }
    } else a->segurar_x = 0;

    if ((novo & C_Y) && jogo_pegar_pepita(&a->j)) {
        char n[24], s[96];
        espalhar(a, (float)a->j.pepita_x, (float)a->j.pepita_y, 30, 1);
        if (a->j.ultima_pepita > 0) {
            formatar(a->j.ultima_pepita, n, sizeof n);
            snprintf(s, sizeof s, "Você ganhou %s de ouro", n);
            avisar(a, "PEPITA!", s);
        } else avisar(a, "FRENESI x7!", "Produção e clique x7 por 20 segundos");
    }

    jogo_passo(&a->j, dt);
    a->eventos = a->j.eventos;
    a->j.eventos = 0;
    if (a->eventos & EV_CONQUISTA)
        avisar(a, "CONQUISTA DESBLOQUEADA", CONQ[a->j.ultima_conquista].nome);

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
    snprintf(s, sizeof s, "de ouro  |  %s por segundo", n);
    sombra(MX, 134, 20, CINZA, 1, s);
    formatar(jogo_por_clique(j), n, sizeof n);
    snprintf(s, sizeof s, "+%s por clique", n);
    sombra(MX, 160, 20, 0xFFFFE590, 1, s);

    float lado = 330 * (1 - 0.07f * a->aperto) + sinf(a->t * 2.2f) * 4;
    spr(S_BOLA, MX - lado * 0.42f, MY + lado * 0.40f, lado * 0.84f, lado * 0.2f, 0x60000000);
    spr(S_MOEDA, MX - lado / 2 + tx, MY - lado / 2, lado, lado, 0xFFFFFFFF);

    for (int i = 0; i < NPART; i++) {
        const Part *p = &a->part[i];
        if (p->vida <= 0) continue;
        spr(p->tipo ? S_PEPITA : S_MOEDA, p->x - p->tam / 2, p->y - p->tam / 2, p->tam, p->tam,
            alfa(0xFFFFFFFF, p->vida * 2.5f));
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
        snprintf(s, sizeof s, "FRENESI x7  %ds", (int)j->frenesi + 1);
        sombra(MX, 636, 30, 0xFFFF9A40, 1, s);
    }

    if (j->pepita_viva > 0) {
        float x = (float)j->pepita_x, y = (float)j->pepita_y + sinf(a->t * 6) * 8;
        float v = j->pepita_viva < 2 && fmodf(a->t, 0.2f) < 0.1f ? 0.35f : 1.0f;
        spr(S_BRILHO, x - 90, y - 90, 180, 180, alfa(0xD0FFF0A0, v));
        spr(S_PEPITA, x - 48, y - 48, 96, 96, alfa(0xFFFFFFFF, v));
        botao(x - 50, y + 46, "Y", 0xFFC99A10, "Pegar!", 0);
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

static void painel(const App *a)
{
    const Jogo *j = &a->j;
    static const char *const abas[NABAS] = { "Garimpo", "Poderes", "Conquistas", "Prestígio" };
    char s[128], n[32];
    caixa(600, 24, 632, 636, 16, 0xD0160F20);
    for (int i = 0; i < NABAS; i++) {
        caixa(614 + i * 152, 36, 148, 40, 10, i == a->aba ? 0xFFF5B82E : 0xFF322442);
        txt(688 + i * 152, 45, 19, i == a->aba ? 0xFF2A1800 : 0xFFD8D0E4, 1, abas[i]);
    }
    int n_lin = linhas(a->aba), r = a->rolagem[a->aba], sel = a->sel[a->aba];
    if (a->aba != ABA_PRESTIGIO) {
        for (int k = 0; k < VISIVEIS && r + k < n_lin; k++) {
            int i = r + k;
            float y = 88 + k * 76.0f;
            if (a->aba == ABA_GARIMPO) {
                /* so aparece o nome depois que o anterior foi comprado */
                int oculto = i > 0 && !j->ger[i - 1] && !j->ger[i] && j->total_run < GER[i].custo * 0.5;
                double c = jogo_custo_gerador(j, i);
                formatar(GER[i].producao, n, sizeof n);
                if (GER[i].producao < 1) snprintf(n, sizeof n, "0,2");
                snprintf(s, sizeof s, "+%s/s cada  -  %s", n, GER[i].desc);
                if (txt_larg(17, s) > 380) snprintf(s, sizeof s, "+%s/s cada", n);
                linha(a, y, i == sel, i, oculto ? "???" : GER[i].nome, oculto ? "Continue garimpando" : s, oculto);
                snprintf(s, sizeof s, "x%d", j->ger[i]);
                txt(1204, y + 38, 20, 0xFFFFFFFF, 2, s);
                preco(y + 9, c, j->ouro >= c);
            } else if (a->aba == ABA_PODERES) {
                linha(a, y, i == sel, NGER + i, POD[i].nome, POD[i].desc, 0);
                if (j->pod[i]) txt(1204, y + 22, 20, 0xFF70E070, 2, "ATIVO");
                else preco(y + 9, POD[i].custo, j->ouro >= POD[i].custo);
            } else {
                linha(a, y, i == sel, 20, CONQ[i].nome, CONQ[i].desc, !j->conq[i]);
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
            snprintf(s, sizeof s, "%d de %d conquistas: +%d%% em todo o ouro", q, NCONQ, q);
        } else if (a->aba == ABA_GARIMPO)
            snprintf(s, sizeof s, "Com 25, 50, 100 e 200 unidades a produção dobra");
        else
            snprintf(s, sizeof s, "Cada poder é comprado uma vez");
        txt(916, 628, 17, CINZA, 1, s);
    } else {
        uint32_t g = jogo_barras_ganhas(j);
        spr(S_BRILHO, 806, 70, 220, 220, 0x70FFD040);
        spr(S_ICONES + 21, 846, 110, 140, 140, 0xFFFFFFFF);
        snprintf(s, sizeof s, "Barras de ouro: %u", (unsigned)j->barras);
        sombra(916, 270, 34, OURO_TXT, 1, s);
        snprintf(s, sizeof s, "Bônus permanente: +%u%% em todo o ouro", (unsigned)j->barras * 5);
        txt(916, 316, 20, 0xFFFFFFFF, 1, s);
        txt(916, 370, 18, CINZA, 1, "Recomece do zero e ganhe barras de ouro.");
        txt(916, 396, 18, CINZA, 1, "Cada barra dá +5% para sempre.");
        txt(916, 422, 18, CINZA, 1, "Conquistas e estatísticas são mantidas.");
        snprintf(s, sizeof s, "Reiniciando agora você ganha: %u", (unsigned)g);
        txt(916, 474, 22, g ? 0xFF70E070 : 0xFFE0605A, 1, s);
        caixa(716, 524, 400, 56, 12, g ? 0xFF5A3C70 : 0xFF322442);
        if (a->segurar_x > 0) caixa(716, 524, 400 * a->segurar_x / 2.0f, 56, 12, 0xFFD98A20);
        if (g) txt(916, 540, 21, 0xFFFFFFFF, 1, "Segure X para fazer prestígio");
        else {
            formatar(1e8, n, sizeof n);
            snprintf(s, sizeof s, "Junte %s de ouro para liberar", n);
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
    sombra(640, 116, 44, OURO_TXT, 1, "PAUSA");
    const char *op[4] = { "Continuar", j->efeitos ? "Sons: ligados" : "Sons: desligados",
                          j->vibracao ? "Vibração: ligada" : "Vibração: desligada", "Salvar e sair" };
    for (int i = 0; i < 4; i++) {
        caixa(430, 192 + i * 62.0f, 420, 52, 12, i == a->pausa_sel ? 0xFFF5B82E : 0xFF3A2A4E);
        txt(640, 205 + i * 62.0f, 23, i == a->pausa_sel ? 0xFF2A1800 : 0xFFFFFFFF, 1, op[i]);
    }
    formatar(j->total_geral, n, sizeof n);
    snprintf(s, sizeof s, "Ouro total: %s", n);
    txt(640, 458, 20, CINZA, 1, s);
    formatar(j->cliques, n, sizeof n);
    snprintf(s, sizeof s, "Cliques: %s", n);
    txt(640, 488, 20, CINZA, 1, s);
    snprintf(s, sizeof s, "Pepitas: %d   Prestígios: %u", (int)j->pepitas, (unsigned)j->prestigios);
    txt(640, 518, 20, CINZA, 1, s);
    int seg = (int)j->segundos;
    snprintf(s, sizeof s, "Tempo de jogo: %dh %02dmin", seg / 3600, seg / 60 % 60);
    txt(640, 548, 20, CINZA, 1, s);
    float x = 508;
    botao(x, 584, "A", 0xFF3C9A3C, "Escolher", &x);
    botao(x, 584, "B", 0xFFC0392B, "Voltar", &x);
}

void app_desenhar(const App *a)
{
    fundo(a);
    lado_moeda(a);
    painel(a);
    float x = 56;
    botao(x, 672, "A", 0xFF3C9A3C, "", 0);
    botao(x + 36, 672, "RT", 0xFF6A6478, "Clicar", &x);
    botao(x, 672, "X", 0xFF2F6FD0, "Comprar", &x);
    botao(x, 672, "Y", 0xFFC99A10, "Pepita", &x);
    botao(x, 672, "LB", 0xFF6A6478, "", 0);
    botao(x + 46, 672, "RB", 0xFF6A6478, "Abas", &x);
    botao(x, 672, "START", 0xFF6A6478, "Pausa", &x);
    if (a->aviso_t > 0) {
        float al = a->aviso_t > 0.4f ? 1 : a->aviso_t / 0.4f;
        caixa(70, 190, 460, 76, 14, alfa(0xF02A1C3C, al));
        txt(300, 200, 24, alfa(OURO_TXT, al), 1, a->aviso);
        txt(300, 234, 18, alfa(0xFFFFFFFF, al), 1, a->aviso2);
    }
    if (a->pausa) tela_pausa(a);
}
