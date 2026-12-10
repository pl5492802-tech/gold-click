/* Regras do jogo: nada aqui depende do console. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>

#define NGER 8        /* geradores (producao automatica) */
#define NPOD 12       /* poderes (compra unica) */
#define NCONQ 15      /* conquistas */
#define NMACICA 10    /* barras macicas do Cofre Real */
#define PRESTIGIOS_COFRE 5

enum { P_FERRO, P_LUVA, P_PEPITA, P_ACO, P_IMA, P_TURNO, P_AUTO, P_MIDAS, P_DIAMANTE, P_DINAMITE, P_SORTE, P_LASER };
enum { EV_CLIQUE = 1, EV_CRITICO = 2, EV_COMPRA = 4, EV_CONQUISTA = 8, EV_PEPITA_SURGIU = 16,
       EV_PEPITA = 32, EV_PRESTIGIO = 64, EV_NEGADO = 128 };

typedef struct { const char *nome, *desc; double custo, producao; const char *nome_es, *desc_es; } Gerador;
typedef struct { const char *nome, *desc; double custo; const char *nome_es, *desc_es; } Poder;
typedef struct { const char *nome, *desc, *nome_es, *desc_es; } Conquista;

/* idioma: 0 = portugues, 1 = espanhol */
extern int g_idioma;
#define TR(pt, es) (g_idioma ? (es) : (pt))
#define NOME(t) TR((t).nome, (t).nome_es)
#define DESC(t) TR((t).desc, (t).desc_es)
extern const Gerador GER[NGER];
extern const Poder POD[NPOD];
extern const Conquista CONQ[NCONQ];

typedef struct {
    /* gravado */
    double ouro, total_run, total_geral, cliques, criticos, pepitas, segundos;
    int ger[NGER];
    uint8_t pod[NPOD], conq[NCONQ];
    uint32_t barras, prestigios;
    uint8_t efeitos, vibracao, idioma;   /* idioma vai gravado junto com a vibracao (bit 1) */
    uint8_t macicas;          /* barras do cofre: cada uma dobra o ouro, nao somem no prestigio */
    /* so durante o jogo */
    float combo;              /* 0..1, enche clicando */
    float pepita_t;           /* tempo ate surgir a proxima */
    float pepita_viva;        /* > 0: pepita na tela */
    float frenesi;            /* > 0: producao e clique x7 */
    float auto_t;
    int pepita_x, pepita_y;
    uint32_t rng;
    unsigned eventos;         /* EV_*: quem le zera */
    double ultimo_ganho;      /* do ultimo clique */
    double ultima_pepita;     /* ouro da ultima pepita; 0 = foi frenesi */
    int ultima_conquista;
} Jogo;

void   jogo_novo(Jogo *j, uint32_t semente);
void   jogo_passo(Jogo *j, float dt);
void   jogo_clicar(Jogo *j);
double jogo_por_segundo(const Jogo *j);
double jogo_por_clique(const Jogo *j);        /* sem critico */
float  jogo_mult_combo(const Jogo *j);
double jogo_custo_gerador(const Jogo *j, int i);
int    jogo_comprar_gerador(Jogo *j, int i);
int    jogo_comprar_poder(Jogo *j, int i);
int    jogo_cofre_aberto(const Jogo *j);
double jogo_custo_macica(const Jogo *j);
int    jogo_comprar_macica(Jogo *j);
int    jogo_pegar_pepita(Jogo *j);
uint32_t jogo_barras_ganhas(const Jogo *j);   /* quantas um prestigio daria agora */
int    jogo_prestigiar(Jogo *j);

/* salvamento: formato fixo, big-endian, com soma de verificacao */
#define SAVE_TAM_V1 (8 + 7 * 8 + NGER * 4 + NPOD + NCONQ + 4 + 4 + 2 + 4)   /* sem o cofre */
#define SAVE_TAM (SAVE_TAM_V1 + 1)
void jogo_serializar(const Jogo *j, uint8_t b[SAVE_TAM]);
int  jogo_carregar(Jogo *j, const uint8_t *b, int n);   /* 1 se o arquivo vale */

void formatar(double v, char *s, int n);      /* 1234567 -> "1,23 mi" */
#endif
