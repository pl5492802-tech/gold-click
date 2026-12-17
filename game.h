/* Regras do jogo: nada aqui depende do console. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>

#define NGER_ANT 8    /* garimpos dos saves antigos */
#define NGER 10        /* geradores (producao automatica) */
#define NPOD 12       /* poderes (compra unica) */
#define NPODC 6       /* poderes de cristal (nao somem no prestigio) */
#define NPODL 6       /* poderes de lava */
#define NPODW 6       /* poderes aquaticos */       /* poderes de lava */
#define NPODX 3       /* melhorias novas de cada mundo */
#define NPODA 6       /* poderes celestiais */
#define ASTRO_ABRE 1e11 /* corais totais para liberar o Mundo Celestial */
#define LAVA_ABRE 1e9
#define AQUA_ABRE 1e12 /* magma total para liberar o Mundo Aquatico */
#define NCONQ_ANT 15  /* conquistas dos saves antigos (formato v1) */
#define NCONQ 48      /* conquistas */
#define NMACICA 10    /* barras macicas do Cofre Real */
#define NAFK 5        /* niveis das melhorias do ganho offline */
#define PRESTIGIOS_COFRE 3
#define ASC_MIN 1e9          /* lava juntada na jornada para poder ascender (rende 1 estrela) */
#define ESTRELAS_FINAL 25    /* Coroa Eterna: o objetivo final */
/* missoes diarias */
#define NMISSOES 3           /* missoes por dia */
#define NTIPOS_MISSAO 5      /* tipos sorteados: 3 por dia */
#define DIA_FUSO (-3 * 3600) /* o dia vira a meia-noite de Brasilia (UTC-3); mude aqui se o relogio do console estiver em outro fuso */
#define BAU_MIN 30           /* minutos de producao do Bau Diario */
#define BAU_BONUS_DIA 3      /* a partir do 3o dia seguido o premio de producao ganha +25% */
#define BAU_ESPECIAL_DIA 7   /* o 7o dia seguido abre o Bau Especial (o ciclo recomeca depois) */

enum { P_FERRO, P_LUVA, P_PEPITA, P_ACO, P_IMA, P_TURNO, P_AUTO, P_MIDAS, P_DIAMANTE, P_DINAMITE, P_SORTE, P_LASER };
enum { EV_CLIQUE = 1, EV_CRITICO = 2, EV_COMPRA = 4, EV_CONQUISTA = 8, EV_PEPITA_SURGIU = 16,
       EV_PEPITA = 32, EV_PRESTIGIO = 64, EV_NEGADO = 128, EV_ERUPCAO = 256, EV_MISSAO = 512 };

/* premios da pepita */
enum { PR_OURO, PR_FRENESI, PR_FURIA, PR_CRITICO, PR_PROMO, PR_TESOURO, PR_RESSONANCIA, PR_ERUPCAO, PR_CALOR };

typedef struct { const char *nome, *desc; double custo, producao; const char *nome_es, *desc_es; } Gerador;
typedef struct { const char *nome, *desc; double custo; const char *nome_es, *desc_es; } Poder;
/* recompensa extra de uma conquista (alem dos pontos de bonus geral) */
enum { RC_NADA, RC_CLIQUE, RC_PEPITA, RC_PEPITA_T, RC_CRITICO, RC_BARATO, RC_OFFLINE, RC_CALOR, RC_FRENESI };
typedef struct { const char *nome, *desc, *nome_es, *desc_es; int pts, rec, val; } Conquista;
enum { M_CLIQUES, M_PEPITAS, M_CRITICOS, M_MAQUINAS, M_TEMPO };   /* tipos de missao diaria */
/* o que o Bau Diario deu (ou daria): escolha 0 = producao, 1 = barra do Cofre */
typedef struct { int escolha, ciclo, bonus, especial; double ouro, cristal, magma, segundos; uint32_t barras; } Bau;
/* o que o jogador ganhou enquanto o console estava desligado */
typedef struct { double segundos, pagos, ouro, cristal, magma; int limitado; } Retorno;

/* idioma: 0 = portugues, 1 = espanhol */
extern int g_idioma;
#define TR(pt, es) (g_idioma ? (es) : (pt))
#define NOME(t) TR((t).nome, (t).nome_es)
#define DESC(t) TR((t).desc, (t).desc_es)
extern const Gerador GER[NGER];
extern const Gerador GERC[NGER];   /* maquinas do Mundo de Cristal */
extern const Poder POD[NPOD];
extern const Poder PODX[5][NPODX];
extern const Poder PODC[NPODC];
extern const Gerador GERL[NGER];
extern const Gerador GERW[NGER]; /* maquinas de coral do Mundo Aquatico */   /* maquinas do Mundo de Lava */
extern const Poder PODL[NPODL];
extern const Poder PODW[NPODW];
extern const Gerador GERA[NGER];   /* maquinas do Mundo Celestial */
extern const Poder PODA[NPODA];
extern const Conquista CONQ[NCONQ];

typedef struct {
    /* gravado */
    double ouro, total_run, total_geral, cliques, criticos, pepitas, segundos;
    int ger[NGER];
    uint8_t pod[NPOD], conq[NCONQ];
    uint8_t podx[5];          /* melhorias novas: um bit por melhoria, por mundo (gravado) */
    uint32_t barras, prestigios;
    uint8_t efeitos, vibracao, idioma;   /* idioma vai gravado junto com a vibracao (bit 1) */
    uint8_t musica;           /* gravado junto com os efeitos (bit 1 = desligada), assim saves antigos tocam musica */
    uint8_t macicas;          /* barras do cofre: cada uma dobra o ouro, nao somem no prestigio */
    double cristal, cristal_total;   /* Mundo de Cristal: nao some no prestigio */
    int gerc[NGER];
    uint8_t mundo;            /* 0 = ouro, 1 = cristal, 2 = lava, 3 = aquatico */
    uint8_t podc[NPODC];
    double magma, magma_total;       /* Mundo de Lava */
    double corais, corais_total;   /* Mundo Aquatico: economia independente */
    int gerw[NGER];
    uint8_t podw[NPODW];
    double astros, astros_total;   /* Mundo Celestial: economia independente */
    int gera[NGER];
    uint8_t poda[NPODA];
    int gerl[NGER];
    uint8_t podl[NPODL];
    int64_t visto;            /* ultima hora (UTC, s) vista pelo jogo; nunca anda para tras */
    uint8_t afk_tempo, afk_efic;   /* niveis 0..NAFK-1 das melhorias offline (nao somem no prestigio) */
    float calor;              /* 0..1: enche clicando na lava; cheio = erupcao */
    double ultima_erupcao;
    /* Ascensao (gravado): reinicia os tres mundos e da estrelas permanentes */
    uint32_t estrelas, ascensoes;
    uint32_t erupcoes, frenesis, offline_vezes, rank_vezes;   /* contadores das conquistas (gravado) */
    double cristal_base, magma_base;   /* totais no instante da ultima ascensao (a jornada atual = total - base) */
    /* Missoes diarias (gravado) */
    uint32_t dia;             /* numero do dia das missoes de hoje (0 = ainda sem relogio) */
    uint32_t ultimo_ok;       /* ultimo dia em que o Bau Diario foi aberto */
    uint32_t seq;             /* dias seguidos com o bau aberto */
    uint8_t dia_feitas;       /* bits 0..2: missoes ja cumpridas hoje; bit 3: bau aberto hoje */
    double dia_base[NTIPOS_MISSAO];   /* contadores no inicio do dia: progresso = contador - base */
    double maq_compradas;     /* maquinas compradas desde sempre (conta para a missao) */
    /* so durante o jogo */
    float combo;              /* 0..1, enche clicando */
    float pepita_t;           /* tempo ate surgir a proxima */
    float pepita_viva;        /* > 0: pepita na tela */
    float frenesi;            /* > 0: producao e clique x7 */
    uint8_t clq[9];           /* melhorador de clique: [mundo*3 + 0 forca, 1 chance, 2 dano] (gravado) */
    uint8_t dourado[3];       /* Clique Dourado: +1 no clique por nivel, um por mundo (gravado) */
    uint8_t tiers[9];         /* Diamante, Rubi e Lendario: [mundo*3 + tier] (gravado) */
    uint8_t extra[6];         /* dois cliques exclusivos por mundo: [mundo*2 + 0/1] (gravado) */
    float auto_t;
    float bonus_t;            /* > 0: bonus temporario da pepita (nao vai pro save) */
    int premio;               /* PR_*: o que a ultima pepita deu */
    int pepita_x, pepita_y;
    uint32_t rng;
    unsigned eventos;         /* EV_*: quem le zera */
    double ultimo_ganho;      /* do ultimo clique */
    double ultima_pepita;     /* ouro da ultima pepita; 0 = foi frenesi */
    int ultima_conquista;
    int ultima_missao;        /* ultima missao cumprida (para o aviso) */
    int dia_nova;             /* 1 = o dia virou e as missoes mudaram (o app avisa e zera) */
} Jogo;

void   jogo_novo(Jogo *j, uint32_t semente);
void   jogo_passo(Jogo *j, float dt);
void   jogo_clicar(Jogo *j);
double jogo_por_segundo(const Jogo *j);
double jogo_por_clique(const Jogo *j);        /* sem critico */
float  jogo_mult_combo(const Jogo *j);
double jogo_custo_gerador(const Jogo *j, int i);
int    jogo_comprar_gerador(Jogo *j, int i);
/* compra em quantidade: mundo 0 ouro, 1 cristal, 2 lava, 3 corais; n unidades (n <= 0: o maximo que der) */
int    jogo_lote(const Jogo *j, int mundo, int i, int n, double *custo);   /* quantas compraria (ate n) e o custo total */
int    jogo_comprar_lote(Jogo *j, int mundo, int i, int n);                /* quantas comprou */
int    jogo_comprar_poder(Jogo *j, int i);
int    jogo_comprar_podx(Jogo *j, int i);      /* melhorias novas do mundo atual */
int    jogo_cofre_aberto(const Jogo *j);
double jogo_custo_macica(const Jogo *j);
int    jogo_comprar_macica(Jogo *j);
int    jogo_pegar_pepita(Jogo *j);
int    jogo_clq_max(int k);
double jogo_clq_custo(const Jogo *j, int k);      /* do mundo atual */
int    jogo_comprar_clq(Jogo *j, int k);
int    jogo_clq_nivel(const Jogo *j, int k);
int    jogo_clq_travado(const Jogo *j, int k);     /* precisa de 10 niveis do clique anterior */
int    jogo_cristal_aberto(const Jogo *j);
double jogo_cristal_por_segundo(const Jogo *j);
double jogo_cristal_por_clique(const Jogo *j);  /* sem critico */
double jogo_custo_gerc(const Jogo *j, int i);
int    jogo_comprar_gerc(Jogo *j, int i);
double jogo_bonus_cristal(const Jogo *j);       /* multiplicador que o cristal da no ouro */
int    jogo_trocar_mundo(Jogo *j);
int    jogo_mundo_aberto(const Jogo *j, int m);   /* 0 ouro, 1 cristal, 2 lava */
int    jogo_ir_mundo(Jogo *j, int m);             /* vai direto para o mundo m, se estiver aberto */
int    jogo_comprar_podc(Jogo *j, int i);
int    jogo_lava_aberto(const Jogo *j);
double jogo_lava_por_segundo(const Jogo *j);
double jogo_lava_por_clique(const Jogo *j);
double jogo_custo_gerl(const Jogo *j, int i);
int    jogo_comprar_gerl(Jogo *j, int i);
int    jogo_comprar_podl(Jogo *j, int i);
double jogo_aqua_por_segundo(const Jogo *j);
double jogo_aqua_por_clique(const Jogo *j);
double jogo_custo_gerw(const Jogo *j, int i);
int    jogo_comprar_gerw(Jogo *j, int i);
int    jogo_comprar_podw(Jogo *j, int i);
int    jogo_aqua_aberto(const Jogo *j);
double jogo_astro_por_segundo(const Jogo *j);
double jogo_astro_por_clique(const Jogo *j);
double jogo_custo_gera(const Jogo *j, int i);
int    jogo_comprar_gera(Jogo *j, int i);
int    jogo_comprar_poda(Jogo *j, int i);
int    jogo_astro_aberto(const Jogo *j);
double jogo_bonus_calor(const Jogo *j);         /* x1,0 a x1,5: calor da lava na producao de lava */
double jogo_bonus_recife(const Jogo *j);        /* Mundo Aquatico: bonus por tipo de maquina diferente */
double jogo_bonus_orbita(const Jogo *j);        /* Mundo Celestial: bonus por maquina dos outros mundos */
double jogo_bonus_lava(const Jogo *j);          /* multiplicador que a lava da no cristal */              /* 0 se o mundo de cristal ainda esta trancado */
/* ganho offline */
int    jogo_afk_horas(const Jogo *j);             /* maximo de horas pagas por ausencia */
int    jogo_afk_pct(const Jogo *j);               /* % da producao que rende fora */
double jogo_afk_custo(const Jogo *j, int i);      /* i: 0 tempo, 1 eficiencia; 0 = no maximo */
int    jogo_comprar_afk(Jogo *j, int i);
void   jogo_afk_por_hora(const Jogo *j, double *ouro, double *cristal, double *magma);
void   jogo_marcar_hora(Jogo *j, int64_t agora); /* chame a cada salvamento */
int    jogo_retorno(Jogo *j, int64_t agora, Retorno *r);   /* ao abrir: paga a ausencia; 1 se pagou */
/* ascensao: reinicia ouro, cristal e lava; estrelas dao bonus permanente em tudo */
double   jogo_cristal_run(const Jogo *j);      /* cristal juntado na jornada atual */
double   jogo_magma_run(const Jogo *j);        /* lava juntada na jornada atual */
uint32_t jogo_estrelas_ganhas(const Jogo *j);  /* quantas uma ascensao daria agora */
double   jogo_bonus_estrelas(const Jogo *j);   /* 1 + 0,5 por estrela */
int      jogo_ascender(Jogo *j);
/* conquistas: pontos viram bonus geral (+1% por ponto); cada uma pode dar uma recompensa extra */
int         jogo_conq_pts(const Jogo *j);            /* soma dos pontos das conquistas ganhas */
int         jogo_conq_rec(const Jogo *j, int rec);   /* soma dos valores da recompensa RC_* */
int         jogo_conq_qtd(const Jogo *j);
const char *jogo_titulo(const Jogo *j);              /* titulo pela quantidade de conquistas */
/* missoes diarias: 3 por dia (sorteadas pelo numero do dia); cumprir as 3 libera o Bau Diario, que se abre uma vez por dia.
   Dias seguidos (bau aberto) aumentam o premio; faltar um dia zera a sequencia. */
int    jogo_missoes_ativas(const Jogo *j);                        /* 0 = sem relogio valido: sem missoes */
void   jogo_missao(const Jogo *j, int i, int *tipo, double *prog, double *meta);
int    jogo_missao_feita(const Jogo *j, int i);
int    jogo_bau_pronto(const Jogo *j);                            /* 3 missoes cumpridas e bau ainda fechado */
int    jogo_bau_aberto(const Jogo *j);                            /* ja abriu hoje */
int    jogo_ciclo_hoje(const Jogo *j);                            /* 1..7: dia da sequencia que o bau de hoje vale */
void   jogo_bau_previa(const Jogo *j, int escolha, Bau *b);       /* o que daria agora (nao aplica) */
int    jogo_bau_abrir(Jogo *j, int escolha, Bau *b);              /* 1 se abriu */
int64_t jogo_dia_restante(const Jogo *j);                         /* segundos ate as proximas missoes (0 = desconhecido) */
uint32_t jogo_barras_ganhas(const Jogo *j);   /* quantas um prestigio daria agora */
int    jogo_prestigiar(Jogo *j);

/* salvamento: formato fixo, big-endian, com soma de verificacao */
#define SAVE_TAM_V1 (8 + 7 * 8 + NGER_ANT * 4 + NPOD + NCONQ_ANT + 4 + 4 + 2 + 4)   /* sem o cofre */
#define SAVE_TAM_V2 (SAVE_TAM_V1 + 1)
#define SAVE_TAM_V3 (SAVE_TAM_V2 + 2 * 8 + NGER_ANT * 4 + 1)   /* com o Mundo de Cristal */
#define SAVE_TAM_V4 (SAVE_TAM_V3 + NPODC)               /* com os poderes de cristal */
#define SAVE_TAM_V5 (SAVE_TAM_V4 + 2 * 8 + NGER_ANT * 4 + NPODL)   /* com o Mundo de Lava */
#define SAVE_TAM_V6 (SAVE_TAM_V5 + 8 + 2)                          /* com a hora e o ganho offline */
#define SAVE_TAM_V7 (SAVE_TAM_V6 + 9)
#define SAVE_TAM_V8 (SAVE_TAM_V7 + 3)
#define SAVE_TAM_V9 (SAVE_TAM_V8 + 9)
#define SAVE_TAM_V10 (SAVE_TAM_V9 + 6)                         /* com o melhorador de clique */
#define SAVE_TAM_V11 (SAVE_TAM_V10 + 4 + 4 + 8 + 8)            /* com a Ascensao */
#define SAVE_TAM_V12 (SAVE_TAM_V11 + 16 + (NCONQ - NCONQ_ANT))  /* com as conquistas novas */
#define SAVE_TAM_V13 (SAVE_TAM_V12 + 4 + 4 + 4 + 1 + NTIPOS_MISSAO * 8 + 8)
#define SAVE_TAM_V14 (SAVE_TAM_V13 + 16 + NGER_ANT * 4 + NPODW) /* Mundo Aquatico */   /* com as missoes diarias */
#define SAVE_TAM_V15 (SAVE_TAM_V14 + 16 + NGER_ANT * 4 + NPODA)     /* Mundo Celestial */
#define SAVE_TAM_V16 (SAVE_TAM_V15 + 5)
#define SAVE_TAM (SAVE_TAM_V16 + 5 * (NGER - NGER_ANT) * 4)                          /* melhorias novas */
void jogo_serializar(const Jogo *j, uint8_t b[SAVE_TAM]);
int  jogo_carregar(Jogo *j, const uint8_t *b, int n);   /* 1 se o arquivo vale */

void formatar(double v, char *s, int n);      /* 1234567 -> "1,23 mi" */
#endif
