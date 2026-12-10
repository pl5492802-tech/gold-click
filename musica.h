/* Musica de fundo sintetizada (sem arquivos de audio). Independe do console. */
#ifndef MUSICA_H
#define MUSICA_H
void musica_iniciar(int taxa_hz);      /* uma vez, antes de usar o resto */
void musica_ligar(int ligada);         /* liga/desliga (pode ser chamada de qualquer thread) */
void musica_faixa(int faixa);          /* comeca esta faixa do zero (0..2) */
void musica_mixar(float *mono, int n); /* SOMA n amostras de musica em mono; so a thread de audio chama */
#endif
