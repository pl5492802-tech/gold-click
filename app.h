/* Telas, controles e animacoes. Independe do console. */
#ifndef APP_H
#define APP_H
#include "game.h"

enum { C_A = 1, C_B = 2, C_X = 4, C_Y = 8, C_LB = 16, C_RB = 32, C_RT = 64, C_START = 128,
       C_CIMA = 256, C_BAIXO = 512, C_ESQ = 1024, C_DIR = 2048, C_BACK = 4096, C_LT = 8192 };
enum { ABA_GARIMPO, ABA_PODERES, ABA_CONQUISTAS, ABA_PRESTIGIO, ABA_OFFLINE, ABA_COFRE, ABA_ASCENSAO, ABA_MISSOES, NABAS };
#define ASC_SEGURAR 3.0f   /* segundos segurando X para ascender */
#define NPART 140
#define INTRO_DUR 7.5f     /* abertura */
#define INTRO_ESTOURO 3.8f /* quando a moeda estoura */
#define NFLUT 24
#define LOBBY_CICLO 1.0f   /* um clique da mao no lobby a cada ciclo */
#define LOBBY_BATE 0.55f   /* instante do ciclo em que a mao toca a moeda */

typedef struct { float x, y, vx, vy, vida, tam; int tipo; } Part;
typedef struct { float x, y, vida; int crit; char s[32]; } Flut;
/* ranking mundial online */
#define RANK_MAX 10
enum { RANK_NADA, RANK_CARREGANDO, RANK_OK, RANK_ERRO, RANK_SEM_CHAVE };
typedef struct { char nome[24]; double pontos; } RankLinha;

typedef struct {
    Jogo j;
    int aba, sel[NABAS], rolagem[NABAS];
    int pausa, pausa_sel;
    int rank_da_pausa;     /* o ranking foi aberto pelo menu de pausa (B volta para ela) */
    int config, config_sel; /* tela Configuracoes do lobby: 0 musica, 1 efeitos, 2 idioma, 3 restaurar, 4 voltar */
    int mapa, mapa_sel;    /* mapa de mundos (BACK) */
    float mapa_neg;        /* > 0: tentou entrar num mundo trancado */
    float intro_t;         /* > 0: tela de creditos na abertura */
    float intro_prox;      /* instante do proximo clique da abertura */
    int estourou;
    float salvo_t;
    int salvo_ok;
    float t, aperto, tremor, segurar_x, repetir, aviso_t, auto_t;
    int qtd;               /* quantidade por compra: 0 = x1, 1 = x10, 2 = x100, 3 = maximo */
    float fogo;            /* 0..1: sobe e desce suave com o frenesi (a tela pega fogo) */
    char aviso[96], aviso2[96];
    Part part[NPART];
    Flut flut[NFLUT];
    int ipart, iflut;
    uint32_t sorte;        /* sorteio dos efeitos visuais */
    unsigned eventos;      /* copia dos eventos deste quadro, para som e vibracao */
    int lobby, lobby_sel;  /* menu principal depois da abertura (0 Jogar, 1 Ranking, 2 Config, 3 Creditos, 4 Sair) */
    int creditos;          /* tela Creditos aberta pelo lobby */
    float lobby_fase;      /* relogio do clique animado da moeda no lobby (0..LOBBY_CICLO) */
    int tela_saves, save_sel, slot_ativo, slot_pedido;
    Jogo saves[3]; uint8_t save_existe[3];
    int lava_avisada;      /* ja mostrou o aviso do vulcao */
    int gravar, sair;      /* pedidos para a plataforma */
    int update_oculto, update_reabrir; /* modal do atualizador */
    int volta;             /* 1 = acabou de abrir, 2 = tela "bem-vindo de volta" aberta */
    Retorno ret;
    int ranking;           /* tela do ranking mundial aberta (Y no lobby) */
    int rank_visto;        /* abriu o ranking antes de escolher o save: conta para a conquista ao entrar */
    int rank_pedir;        /* pedido para a plataforma: enviar pontuacao e baixar o Top */
    double rank_pontos;    /* melhor ouro total entre os saves (vai para o ranking) */
    int rank_estado, rank_n, rank_erro;   /* rank_erro: motivo da falha de rede (ver rede.c) */
    int rank_mundo;        /* aba do ranking: 0 ouro, 1 cristal, 2 lava, 3 aquatico, 4 celestial */
    double rank_todos[5];  /* melhor total de cada mundo entre os saves */
    RankLinha rank[RANK_MAX];
    char rank_eu[24];      /* gamertag de quem esta jogando ("" = ninguem entrou) */           /* o que rendeu enquanto o console ficou desligado */
} App;

void app_iniciar(App *a, uint32_t semente);
void app_passo(App *a, unsigned segurando, unsigned novo, float dt);
void app_salvo(App *a, int ok);        /* a plataforma avisa o resultado da gravacao */
void app_carregado(App *a);
void app_slot_info(App *a, int slot, const Jogo *j, int existe);
void app_slot_ativar(App *a, int slot, const Jogo *j, int existe);            /* um salvamento foi lido ao abrir */
void app_voltou(App *a, const Retorno *r);   /* mostra o ganho offline quando o jogador entra */
void app_desenhar(const App *a);
#endif
