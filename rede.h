/* Ranking mundial online (dreamlo.com, HTTP simples). So o console usa; o PC nao. */
#ifndef REDE_H
#define REDE_H
#include "app.h"
/* pede, em segundo plano: envia a pontuacao (se nome != NULL e pontos > 0) e baixa o Top */
void rede_ranking_pedir(const char *nome, const double pontos[3], int mundo);
/* 1 quando o pedido terminou (copia o resultado para o app); 0 enquanto trabalha ou sem pedido */
int  rede_ranking_pegar(App *a);
#endif
