#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

int g_idioma;

const Gerador GER[NGER] = {
    { "Peneira",          "Separa pó de ouro do rio",        15,     0.2, "Tamiz", "Separa polvo de oro del río" },
    { "Garimpeiro",       "Cava ouro dia e noite",           100,    1, "Minero", "Cava oro día y noche" },
    { "Carrinho de Mina", "Traz pedras cheias de ouro",      1100,   8, "Vagoneta", "Trae piedras llenas de oro" },
    { "Escavadeira",      "Revira a montanha inteira",       12000,  47, "Excavadora", "Remueve la montaña entera" },
    { "Mina Profunda",    "Veios de ouro lá no fundo",       130000, 260, "Mina Profunda", "Vetas de oro allá en el fondo" },
    { "Refinaria",        "Derrete minério em ouro puro",    1.8e6,  1400, "Refinería", "Funde mineral en oro puro" },
    { "Banco de Ouro",    "Ouro que gera mais ouro",         3.3e7,  7800, "Banco de Oro", "Oro que genera más oro" },
    { "Portal Dourado",   "Busca ouro em outro mundo",       6e8,    44000, "Portal Dorado", "Busca oro en otro mundo" },
};

const Poder POD[NPOD] = {
    { "Picareta de Ferro",    "Clique vale o dobro",                 100, "Pico de Hierro", "El clic vale el doble" },
    { "Luvas Ágeis",          "Combo chega até x4 (antes x2)",       500, "Guantes Ágiles", "Combo llega hasta x4 (antes x2)" },
    { "Olho de Garimpeiro",   "Chance de crítico: 5% para 15%",      2000, "Ojo de Minero", "Crítico: de 5% a 15%" },
    { "Picareta de Aço",      "Clique vale o dobro",                 5000, "Pico de Acero", "El clic vale el doble" },
    { "Ímã de Pepitas",       "Pepitas aparecem 2x mais",            10000, "Imán de Pepitas", "Pepitas salen 2x más" },
    { "Turno Dobrado",        "Produção automática +25%",            50000, "Doble Turno", "Producción automática +25%" },
    { "Braço Mecânico",       "Segure A para clicar sozinho",        40000, "Brazo Mecánico", "Mantén A para clic automático" },
    { "Toque de Midas",       "Clique ganha +2% da produção",        250000, "Toque de Midas", "El clic gana +2% de la producción" },
    { "Picareta de Diamante", "Clique vale o triplo",                2e6, "Pico de Diamante", "El clic vale el triple" },
    { "Dinamite",             "Produção automática +50%",            2e7, "Dinamita", "Producción automática +50%" },
    { "Trevo Dourado",        "Crítico vale x15 (antes x7)",         1e8, "Trébol Dorado", "Crítico vale x15 (antes x7)" },
    { "Broca a Laser",        "Produção automática x2",              2e9, "Taladro Láser", "Producción automática x2" },
};

const Conquista CONQ[NCONQ] = {
    { "Primeiro Brilho",   "Clique 1 vez", "Primer Brillo", "Haz clic 1 vez" },
    { "Dedo Quente",       "Clique 100 vezes", "Dedo Caliente", "Haz clic 100 veces" },
    { "Dedo de Aço",       "Clique 1.000 vezes", "Dedo de Acero", "Haz clic 1.000 veces" },
    { "Bolso Cheio",       "Junte 1.000 de ouro", "Bolsillo Lleno", "Junta 1.000 de oro" },
    { "Milionário",        "Junte 1 milhão de ouro", "Millonario", "Junta 1 millón de oro" },
    { "Bilionário",        "Junte 1 bilhão de ouro", "Multimillonario", "Junta mil millones de oro" },
    { "Patrão",            "Tenha 10 garimpeiros", "Patrón", "Ten 10 mineros" },
    { "Império",           "Tenha 50 máquinas", "Imperio", "Ten 50 máquinas" },
    { "Magnata",           "Tenha 150 máquinas", "Magnate", "Ten 150 máquinas" },
    { "Sortudo",           "Acerte 50 críticos", "Afortunado", "Logra 50 críticos" },
    { "Caçador",           "Pegue 1 pepita", "Cazador", "Atrapa 1 pepita" },
    { "Colecionador",      "Pegue 25 pepitas", "Coleccionista", "Atrapa 25 pepitas" },
    { "Poderoso",          "Compre 6 poderes", "Poderoso", "Compra 6 poderes" },
    { "Completo",          "Compre todos os poderes", "Completo", "Compra todos los poderes" },
    { "Lingote",           "Faça 1 prestígio", "Lingote", "Haz 1 prestigio" },
};

static float sorteio(Jogo *j)       /* 0..1 */
{
    uint32_t x = j->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    j->rng = x;
    return (float)(x >> 8) / 16777216.0f;
}

static float espera_pepita(Jogo *j)
{
    float t = 45.0f + 60.0f * sorteio(j);
    return j->pod[P_IMA] ? t * 0.5f : t;
}

void jogo_novo(Jogo *j, uint32_t semente)
{
    memset(j, 0, sizeof *j);
    j->rng = semente ? semente : 0x1234567u;
    j->efeitos = j->vibracao = 1;
    j->pepita_t = 30.0f;
}

static double bonus_geral(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NCONQ; i++) n += j->conq[i];
    return (1.0 + 0.01 * n) * (1.0 + 0.05 * j->barras) * (j->frenesi > 0 ? 7.0 : 1.0) * (double)(1u << j->macicas);
}

/* cada gerador dobra ao chegar em 25, 50, 100 e 200 unidades */
static double marco(int n)
{
    return (n >= 200 ? 16 : n >= 100 ? 8 : n >= 50 ? 4 : n >= 25 ? 2 : 1);
}

double jogo_por_segundo(const Jogo *j)
{
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GER[i].producao * j->ger[i] * marco(j->ger[i]);
    if (j->pod[P_TURNO]) p *= 1.25;
    if (j->pod[P_DINAMITE]) p *= 1.5;
    if (j->pod[P_LASER]) p *= 2;
    return p * bonus_geral(j);
}

float jogo_mult_combo(const Jogo *j)
{
    return 1.0f + j->combo * (j->pod[P_LUVA] ? 3.0f : 1.0f);
}

double jogo_por_clique(const Jogo *j)
{
    double v = 1;
    if (j->pod[P_FERRO]) v *= 2;
    if (j->pod[P_ACO]) v *= 2;
    if (j->pod[P_DIAMANTE]) v *= 3;
    v *= bonus_geral(j);
    if (j->pod[P_MIDAS]) v += 0.02 * jogo_por_segundo(j);
    return v * jogo_mult_combo(j);
}

static void ganhar(Jogo *j, double v)
{
    j->ouro += v;
    j->total_run += v;
    j->total_geral += v;
}

static void conferir(Jogo *j)
{
    int maquinas = 0, poderes = 0;
    for (int i = 0; i < NGER; i++) maquinas += j->ger[i];
    for (int i = 0; i < NPOD; i++) poderes += j->pod[i];
    const int ok[NCONQ] = {
        j->cliques >= 1, j->cliques >= 100, j->cliques >= 1000,
        j->total_geral >= 1e3, j->total_geral >= 1e6, j->total_geral >= 1e9,
        j->ger[1] >= 10, maquinas >= 50, maquinas >= 150,
        j->criticos >= 50, j->pepitas >= 1, j->pepitas >= 25,
        poderes >= 6, poderes >= NPOD, j->prestigios >= 1,
    };
    for (int i = 0; i < NCONQ; i++)
        if (ok[i] && !j->conq[i]) {
            j->conq[i] = 1;
            j->ultima_conquista = i;
            j->eventos |= EV_CONQUISTA;
        }
}

void jogo_clicar(Jogo *j)
{
    double v = jogo_por_clique(j);
    if (sorteio(j) < (j->pod[P_PEPITA] ? 0.15f : 0.05f)) {
        v *= j->pod[P_SORTE] ? 15 : 7;
        j->criticos++;
        j->eventos |= EV_CRITICO;
    }
    ganhar(j, v);
    j->ultimo_ganho = v;
    j->cliques++;
    j->combo += 0.045f;
    if (j->combo > 1) j->combo = 1;
    j->eventos |= EV_CLIQUE;
}

void jogo_passo(Jogo *j, float dt)
{
    ganhar(j, jogo_por_segundo(j) * dt);
    j->segundos += dt;
    j->combo -= dt * 0.22f;
    if (j->combo < 0) j->combo = 0;
    if (j->frenesi > 0) j->frenesi -= dt;
    if (j->pepita_viva > 0) {
        j->pepita_viva -= dt;
        if (j->pepita_viva <= 0) j->pepita_t = espera_pepita(j);
    } else if ((j->pepita_t -= dt) <= 0) {
        j->pepita_viva = 9.0f;
        j->pepita_x = 80 + (int)(sorteio(j) * 380);
        j->pepita_y = 220 + (int)(sorteio(j) * 280);
        j->eventos |= EV_PEPITA_SURGIU;
    }
    conferir(j);
}

int jogo_pegar_pepita(Jogo *j)
{
    if (j->pepita_viva <= 0) return 0;
    j->pepita_viva = 0;
    j->pepita_t = espera_pepita(j);
    j->pepitas++;
    if (sorteio(j) < 0.35f) {
        j->frenesi = 20.0f;
        j->ultima_pepita = 0;
    } else {
        double v = 120 * jogo_por_segundo(j) + 30 * jogo_por_clique(j) + 50;
        ganhar(j, v);
        j->ultima_pepita = v;
    }
    j->eventos |= EV_PEPITA;
    return 1;
}

double jogo_custo_gerador(const Jogo *j, int i)
{
    return ceil(GER[i].custo * pow(1.15, j->ger[i]));
}

int jogo_comprar_gerador(Jogo *j, int i)
{
    double c = jogo_custo_gerador(j, i);
    if (j->ouro < c || j->ger[i] >= 999) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= c;
    j->ger[i]++;
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_comprar_poder(Jogo *j, int i)
{
    if (j->pod[i] || j->ouro < POD[i].custo) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= POD[i].custo;
    j->pod[i] = 1;
    j->eventos |= EV_COMPRA;
    return 1;
}

uint32_t jogo_barras_ganhas(const Jogo *j)
{
    double n = floor(sqrt(j->total_run / 1e8));
    return n > 1e6 ? 1000000u : (uint32_t)n;
}

int jogo_prestigiar(Jogo *j)
{
    uint32_t n = jogo_barras_ganhas(j);
    if (!n) { j->eventos |= EV_NEGADO; return 0; }
    j->barras += n;
    j->prestigios++;
    j->ouro = j->total_run = 0;
    memset(j->ger, 0, sizeof j->ger);
    memset(j->pod, 0, sizeof j->pod);
    j->combo = j->frenesi = j->pepita_viva = 0;
    j->pepita_t = 30.0f;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

int jogo_cofre_aberto(const Jogo *j)
{
    return j->macicas > 0 || j->prestigios >= PRESTIGIOS_COFRE;
}

double jogo_custo_macica(const Jogo *j)
{
    double c = 1e9;
    for (int i = 0; i < j->macicas; i++) c *= 10;
    return c;
}

int jogo_comprar_macica(Jogo *j)
{
    double c = jogo_custo_macica(j);
    if (!jogo_cofre_aberto(j) || j->macicas >= NMACICA || j->ouro < c) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= c;
    j->macicas++;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

/* ---------- salvamento ---------- */
static void p32(uint8_t **b, uint32_t v)
{
    for (int i = 24; i >= 0; i -= 8) *(*b)++ = (uint8_t)(v >> i);
}
static uint32_t l32(const uint8_t **b)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) v = v << 8 | *(*b)++;
    return v;
}
static void pd(uint8_t **b, double d)
{
    uint64_t u;
    memcpy(&u, &d, 8);
    p32(b, (uint32_t)(u >> 32));
    p32(b, (uint32_t)u);
}
static double ld(const uint8_t **b)
{
    uint64_t u = (uint64_t)l32(b) << 32;
    u |= l32(b);
    double d;
    memcpy(&d, &u, 8);
    return d >= 0 && d < 1e300 ? d : 0;
}
static uint32_t soma(const uint8_t *b, int n)
{
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}

void jogo_serializar(const Jogo *j, uint8_t b[SAVE_TAM])
{
    uint8_t *p = b;
    p32(&p, 0x474F4C44u);          /* "GOLD" */
    p32(&p, 2);
    pd(&p, j->ouro); pd(&p, j->total_run); pd(&p, j->total_geral);
    pd(&p, j->cliques); pd(&p, j->criticos); pd(&p, j->pepitas); pd(&p, j->segundos);
    for (int i = 0; i < NGER; i++) p32(&p, (uint32_t)j->ger[i]);
    for (int i = 0; i < NPOD; i++) *p++ = j->pod[i];
    for (int i = 0; i < NCONQ; i++) *p++ = j->conq[i];
    p32(&p, j->barras);
    p32(&p, j->prestigios);
    *p++ = j->efeitos;
    *p++ = (uint8_t)((j->vibracao ? 1 : 0) | (j->idioma ? 2 : 0));
    *p++ = j->macicas;
    p32(&p, soma(b, (int)(p - b)));
}

int jogo_carregar(Jogo *j, const uint8_t *b, int n)
{
    if (n != SAVE_TAM && n != SAVE_TAM_V1) return 0;
    const uint8_t *p = b, *fim = b + n - 4;
    if (l32(&p) != 0x474F4C44u) return 0;
    uint32_t versao = l32(&p);
    if (versao != (n == SAVE_TAM ? 2u : 1u) || l32(&fim) != soma(b, n - 4)) return 0;
    j->ouro = ld(&p); j->total_run = ld(&p); j->total_geral = ld(&p);
    j->cliques = ld(&p); j->criticos = ld(&p); j->pepitas = ld(&p); j->segundos = ld(&p);
    for (int i = 0; i < NGER; i++) { uint32_t v = l32(&p); j->ger[i] = v > 999 ? 999 : (int)v; }
    for (int i = 0; i < NPOD; i++) j->pod[i] = *p++ != 0;
    for (int i = 0; i < NCONQ; i++) j->conq[i] = *p++ != 0;
    j->barras = l32(&p);
    j->prestigios = l32(&p);
    j->efeitos = *p++ != 0;
    j->idioma = (*p & 2) != 0;
    j->vibracao = (*p++ & 1) != 0;
    j->macicas = versao >= 2 ? *p++ : 0;
    if (j->macicas > NMACICA) j->macicas = NMACICA;
    return 1;
}

void formatar(double v, char *s, int n)
{
    static const char *const suf_pt[] = { "", " mil", " mi", " bi", " tri", " qua", " qui", " sex", " sep", " oct", " non", " dec" };
    static const char *const suf_es[] = { "", " mil", " M", " mil M", " B", " mil B", " T", " mil T", " C", " mil C", " Qn", " mil Qn" };
    const char *const *suf = g_idioma ? suf_es : suf_pt;
    int k = 0;
    while (v >= 999.995 && k < 11) { v /= 1000; k++; }
    if (!k) snprintf(s, (size_t)n, "%d", (int)v);
    else if (v >= 1e6) snprintf(s, (size_t)n, "%s%s", TR("MUITO", "MUCHO"), suf[k]);
    else {
        snprintf(s, (size_t)n, "%.*f%s", v < 10 ? 2 : v < 100 ? 1 : 0, v, suf[k]);
        for (char *c = s; *c; c++) if (*c == '.') *c = ',';
    }
}
