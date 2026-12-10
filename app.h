/* Telas, controles e animacoes. Independe do console. */
#ifndef APP_H
#define APP_H
#include "game.h"

enum { C_A = 1, C_B = 2, C_X = 4, C_Y = 8, C_LB = 16, C_RB = 32, C_RT = 64, C_START = 128,
       C_CIMA = 256, C_BAIXO = 512, C_ESQ = 1024, C_DIR = 2048 };
enum { ABA_GARIMPO, ABA_PODERES, ABA_CONQUISTAS, ABA_PRESTIGIO, ABA_COFRE, NABAS };
#define NPART 140
#define INTRO_DUR 7.5f     /* abertura */
#define INTRO_ESTOURO 3.8f /* quando a moeda estoura */
#define NFLUT 24

typedef struct { float x, y, vx, vy, vida, tam; int tipo; } Part;
typedef struct { float x, y, vida; int crit; char s[32]; } Flut;

typedef struct {
    Jogo j;
    int aba, sel[NABAS], rolagem[NABAS];
    int pausa, pausa_sel;
    float intro_t;         /* > 0: tela de creditos na abertura */
    float intro_prox;      /* instante do proximo clique da abertura */
    int estourou;
    float salvo_t;
    int salvo_ok;
    float t, aperto, tremor, segurar_x, repetir, aviso_t, auto_t;
    char aviso[96], aviso2[96];
    Part part[NPART];
    Flut flut[NFLUT];
    int ipart, iflut;
    uint32_t sorte;        /* sorteio dos efeitos visuais */
    unsigned eventos;      /* copia dos eventos deste quadro, para som e vibracao */
    int gravar, sair;      /* pedidos para a plataforma */
} App;

void app_iniciar(App *a, uint32_t semente);
void app_passo(App *a, unsigned segurando, unsigned novo, float dt);
void app_salvo(App *a, int ok);        /* a plataforma avisa o resultado da gravacao */
void app_carregado(App *a);            /* um salvamento foi lido ao abrir */
void app_desenhar(const App *a);
#endif
