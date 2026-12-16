#ifndef GOLD_ATUALIZADOR_H
#define GOLD_ATUALIZADOR_H

#define ATU_SEM_REDE       0
#define ATU_VERIFICANDO    1
#define ATU_ATUALIZADO     2
#define ATU_DISPONIVEL     3
#define ATU_BAIXANDO       4
#define ATU_PRONTO         5
#define ATU_ERRO_DOWNLOAD  6

void atualizador_iniciar(void);
int  atualizador_estado(void);
float atualizador_progresso(void);
const char *atualizador_versao(void);
int  atualizador_baixar(void);
/* Substitui default.xex com segurança e inicia a versão nova. */
int  atualizador_reabrir(void);
/* Chamado no boot. Remove o backup somente se a versão nova já iniciou. */
int  atualizador_limpar_pos_instalacao(void);

#endif
