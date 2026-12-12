/* Ranking mundial: fala com o dreamlo.com por HTTP numa thread, para o jogo nunca travar.
   Pontuacao do dreamlo e inteira, entao vai como log10(ouro+1) * 1e6 (mantem a ordem e cabe em 32 bits);
   na volta o jogo desfaz a conta e mostra o ouro formatado. */
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netdb.h>
#include <unistd.h>
#include "rede.h"
#include "rede_config.h"

#define HOST "dreamlo.com"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int ocupado, pronto, estado;          /* estado: RANK_* */
static RankLinha lido[RANK_MAX];
static int nlido;
static char p_nome[24];
static double p_pontos[3];
static int p_mundo;
static const char *const PRIV[3] = { DREAMLO_PRIVADA, DREAMLO_PRIVADA_2, DREAMLO_PRIVADA_3 };
static const char *const PUB[3]  = { DREAMLO_PUBLICA, DREAMLO_PUBLICA_2, DREAMLO_PUBLICA_3 };

static int chaves_ok(int m)
{
    return strncmp(PRIV[m], "COLE_AQUI", 9) != 0 && strncmp(PUB[m], "COLE_AQUI", 9) != 0;
}

/* GET simples; corpo da resposta em saida. 1 se deu certo */
static int http_get(const char *caminho, char *saida, int max)
{
    struct addrinfo dica, *r = NULL;
    memset(&dica, 0, sizeof dica);
    dica.ai_family = AF_INET;
    dica.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(HOST, "80", &dica, &r) != 0 || !r) return 0;
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { freeaddrinfo(r); return 0; }
    struct timeval tv = { 8, 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    int ok = connect(s, r->ai_addr, r->ai_addrlen) == 0;
    freeaddrinfo(r);
    if (!ok) { close(s); return 0; }
    char pedido[384];
    int n = snprintf(pedido, sizeof pedido,
        "GET %s HTTP/1.0\r\nHost: " HOST "\r\nUser-Agent: GoldClicker360\r\nConnection: close\r\n\r\n", caminho);
    if (send(s, pedido, (size_t)n, 0) != n) { close(s); return 0; }
    static char buf[8192];
    int tot = 0;
    for (;;) {
        int k = (int)recv(s, buf + tot, sizeof buf - 1 - (size_t)tot, 0);
        if (k <= 0) break;
        tot += k;
        if (tot >= (int)sizeof buf - 1) break;
    }
    close(s);
    buf[tot] = 0;
    if (strncmp(buf, "HTTP/1.", 7) != 0 || strncmp(buf + 9, "200", 3) != 0) return 0;
    char *corpo = strstr(buf, "\r\n\r\n");
    if (!corpo) return 0;
    snprintf(saida, (size_t)max, "%s", corpo + 4);
    return 1;
}

/* resposta do /pipe: uma linha por jogador, "nome|pontos|segundos|texto|data|posicao" */
static int ler_pipe(char *t, RankLinha *o)
{
    int n = 0;
    for (char *l = strtok(t, "\r\n"); l && n < RANK_MAX; l = strtok(NULL, "\r\n")) {
        char *bar = strchr(l, '|');
        if (!bar) continue;
        *bar = 0;
        snprintf(o[n].nome, sizeof o[n].nome, "%s", l);
        for (char *c = o[n].nome; *c; c++) if (*c == '+') *c = ' ';
        double sc = strtod(bar + 1, NULL);
        o[n].pontos = pow(10.0, sc / 1e6) - 1;
        if (o[n].pontos < 0) o[n].pontos = 0;
        n++;
    }
    return n;
}

static void *trabalho(void *x)
{
    (void)x;
    static char corpo[8192];
    char caminho[256];
    RankLinha tmp[RANK_MAX];
    int n = 0, est;
    /* envia a pontuacao dos tres mundos e baixa o Top do mundo aberto */
    for (int m = 0; m < 3; m++) {
        if (!chaves_ok(m) || !p_nome[0] || p_pontos[m] <= 0) continue;
        long sc = (long)(log10(p_pontos[m] + 1) * 1e6);
        snprintf(caminho, sizeof caminho, "/lb/%s/add/%s/%ld", PRIV[m], p_nome, sc);
        http_get(caminho, corpo, sizeof corpo);
    }
    if (!chaves_ok(p_mundo)) est = RANK_SEM_CHAVE;
    else {
        snprintf(caminho, sizeof caminho, "/lb/%s/pipe/0/%d", PUB[p_mundo], RANK_MAX);
        if (http_get(caminho, corpo, sizeof corpo)) { n = ler_pipe(corpo, tmp); est = RANK_OK; }
        else est = RANK_ERRO;
    }
    pthread_mutex_lock(&trava);
    memcpy(lido, tmp, sizeof tmp);
    nlido = n; estado = est; pronto = 1; ocupado = 0;
    pthread_mutex_unlock(&trava);
    return NULL;
}

void rede_ranking_pedir(const char *nome, const double pontos[3], int mundo)
{
    pthread_mutex_lock(&trava);
    if (ocupado) { pthread_mutex_unlock(&trava); return; }
    ocupado = 1; pronto = 0;
    /* o dreamlo usa o nome no endereco: so letras, numeros e _ */
    int k = 0;
    if (nome)
        for (const char *c = nome; *c && k < (int)sizeof p_nome - 1; c++) {
            char ch = *c;
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_') p_nome[k++] = ch;
            else if (ch == ' ') p_nome[k++] = '_';
        }
    p_nome[k] = 0;
    memcpy(p_pontos, pontos, sizeof p_pontos);
    p_mundo = mundo;
    pthread_mutex_unlock(&trava);
    pthread_t t;
    if (pthread_create(&t, NULL, trabalho, NULL) == 0) pthread_detach(t);
    else { pthread_mutex_lock(&trava); ocupado = 0; estado = RANK_ERRO; pronto = 1; pthread_mutex_unlock(&trava); }
}

int rede_ranking_pegar(App *a)
{
    int r = 0;
    pthread_mutex_lock(&trava);
    if (pronto) {
        pronto = 0; r = 1;
        a->rank_estado = estado;
        a->rank_n = nlido;
        memcpy(a->rank, lido, sizeof lido);
    }
    pthread_mutex_unlock(&trava);
    return r;
}
