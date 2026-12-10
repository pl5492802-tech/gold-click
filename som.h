/* Efeitos sonoros sintetizados (sinos e moedas, sem ruido). */
#ifndef SOM_H
#define SOM_H
void som_abrir(void);                  /* se o audio falhar, o jogo segue sem som */
void som_fechar(void);
void som_tocar(unsigned eventos);      /* EV_* de game.h */
void som_musica(int ligada);           /* liga/desliga a musica de fundo */
#endif
