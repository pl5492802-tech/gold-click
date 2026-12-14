/* Teste das missoes diarias e do Bau Diario (so a logica; compile com: gcc -I. pc/teste_missoes.c game.c -lm) */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

#define DIA 86400LL
/* 12:00 (hora de Brasilia) do dia n */
#define MEIO(n) ((int64_t)(n) * DIA + 12 * 3600 - DIA_FUSO)

static void cumprir(Jogo *j)   /* faz as 3 missoes do dia */
{
    for (int i = 0; i < NMISSOES; i++) {
        int t; double p, m;
        jogo_missao(j, i, &t, &p, &m);
        switch (t) {
        case M_CLIQUES: j->cliques += m; break;
        case M_PEPITAS: j->pepitas += m; break;
        case M_CRITICOS: j->criticos += m; break;
        case M_MAQUINAS: j->maq_compradas += m; break;
        default: j->segundos += m; break;
        }
    }
    jogo_passo(j, 0.016f);
}

int main(void)
{
    Jogo j; jogo_novo(&j, 1);
    j.ger[0] = 3;

    /* sem relogio valido: sem missoes */
    jogo_marcar_hora(&j, 1000);
    assert(!jogo_missoes_ativas(&j) && !jogo_bau_pronto(&j));
    int ok = jogo_bau_abrir(&j, 0, NULL); assert(!ok);

    /* primeiro dia: missoes sorteadas, 3 tipos diferentes, progresso zerado */
    int64_t d0 = 20000;
    jogo_marcar_hora(&j, MEIO(d0));
    assert(jogo_missoes_ativas(&j) && j.dia == (uint32_t)d0 && j.dia_nova == 1 && j.seq == 0);
    int tipos[3];
    for (int i = 0; i < 3; i++) { double p, m; jogo_missao(&j, i, &tipos[i], &p, &m); assert(p == 0 && m > 0); }
    assert(tipos[0] != tipos[1] && tipos[0] != tipos[2] && tipos[1] != tipos[2]);
    /* sorteio e deterministico e varia de um dia para o outro */
    { Jogo k; jogo_novo(&k, 9); k.dia = (uint32_t)d0; int t2; jogo_missao(&k, 0, &t2, NULL, NULL); assert(t2 == tipos[0]);
      int variou = 0; for (int d = 1; d < 30; d++) { k.dia = (uint32_t)(d0 + d); jogo_missao(&k, 0, &t2, NULL, NULL); if (t2 != tipos[0]) variou = 1; } assert(variou); }

    /* progresso conta so o que acontece depois da virada */
    j.cliques = 100;
    for (int i = 0; i < 3; i++) { double p, m; int t; jogo_missao(&j, i, &t, &p, &m); if (t == M_CLIQUES) assert(p == 100); }
    assert(!jogo_bau_pronto(&j));

    /* cumprir uma por uma: evento a cada missao, bau so depois da terceira */
    { int t; double p, m;
      jogo_missao(&j, 0, &t, &p, &m); j.eventos = 0;
      cumprir(&j); assert(jogo_missao_feita(&j, 0) && jogo_missao_feita(&j, 1) && jogo_missao_feita(&j, 2)); }
    assert(j.eventos & EV_MISSAO);
    assert(jogo_bau_pronto(&j) && !jogo_bau_aberto(&j));

    /* dia 1 da sequencia: 30 min de producao, sem bonus */
    j.ger[1] = 10;
    Bau b, pv; jogo_bau_previa(&j, 0, &pv);
    assert(pv.ciclo == 1 && !pv.bonus && !pv.especial && pv.barras == 0 && pv.segundos == 1800);
    assert(pv.ouro >= jogo_por_segundo(&j) * 1800 * 0.999);
    double ouro0 = j.ouro; uint32_t barras0 = j.barras;
    assert(jogo_bau_abrir(&j, 0, &b) && b.ouro == pv.ouro);
    assert(j.ouro >= ouro0 + pv.ouro - 1e-6 && j.barras == barras0 && j.seq == 1 && jogo_bau_aberto(&j) && !jogo_bau_pronto(&j));
    assert(!jogo_bau_abrir(&j, 0, NULL));                      /* so um bau por dia */
    assert(j.ultimo_ok == j.dia);

    /* nao muda de dia no mesmo dia, mesmo salvando varias vezes */
    jogo_marcar_hora(&j, MEIO(d0) + 3600); assert(j.dia == (uint32_t)d0 && jogo_bau_aberto(&j));

    /* voltar o relogio nao troca nem desfaz nada */
    jogo_marcar_hora(&j, MEIO(d0) - 5 * DIA); assert(j.dia == (uint32_t)d0 && j.visto == MEIO(d0) + 3600);

    /* a virada acontece na meia-noite de Brasilia */
    int64_t quase = (int64_t)(d0 + 1) * DIA - DIA_FUSO - 1;
    jogo_marcar_hora(&j, quase); assert(j.dia == (uint32_t)d0);
    jogo_marcar_hora(&j, quase + 1); assert(j.dia == (uint32_t)d0 + 1);
    assert(jogo_dia_restante(&j) == DIA);

    /* dia 2 (seguido): sequencia mantida, missoes novas zeradas, bau fechado */
    assert(j.seq == 1 && !jogo_bau_aberto(&j) && !jogo_missao_feita(&j, 0) && j.dia_nova);
    j.dia_nova = 0;
    cumprir(&j); assert(jogo_bau_pronto(&j));
    jogo_bau_previa(&j, 0, &pv); assert(pv.ciclo == 2 && !pv.bonus);
    assert(jogo_bau_abrir(&j, 1, &b) && b.barras == 1 && b.segundos == 0 && j.barras == barras0 + 1 && j.seq == 2);

    /* dia 3: +25% na producao */
    jogo_marcar_hora(&j, MEIO(d0 + 2));
    cumprir(&j);
    jogo_bau_previa(&j, 0, &pv); assert(pv.ciclo == 3 && pv.bonus && pv.segundos == 2250);
    Bau pv_barra; jogo_bau_previa(&j, 1, &pv_barra); assert(pv_barra.barras == 1 && pv_barra.segundos == 0);
    assert(jogo_bau_abrir(&j, 0, &b) && j.seq == 3);

    /* dias 4 a 6 mantem o bonus; o dia 7 e o bau especial (barras e producao juntas) */
    for (int d = 3; d <= 5; d++) {
        jogo_marcar_hora(&j, MEIO(d0 + d)); cumprir(&j);
        jogo_bau_previa(&j, 0, &pv); assert(pv.ciclo == d + 1 && pv.bonus && !pv.especial);
        assert(jogo_bau_abrir(&j, 0, &b));
    }
    assert(j.seq == 6);
    jogo_marcar_hora(&j, MEIO(d0 + 6)); cumprir(&j);
    jogo_bau_previa(&j, 0, &pv); assert(pv.ciclo == 7 && pv.especial && !pv.bonus && pv.barras == 3 && pv.segundos == 7200);
    jogo_bau_previa(&j, 1, &pv_barra); assert(pv_barra.barras == 3 && pv_barra.segundos == 7200);   /* a escolha nao importa */
    barras0 = j.barras;
    assert(jogo_bau_abrir(&j, 0, &b) && j.barras == barras0 + 3 && j.seq == 7);
    assert(jogo_ciclo_hoje(&j) == 7);                          /* aberto: ainda mostra o dia 7 */

    /* depois do 7o o ciclo recomeca */
    jogo_marcar_hora(&j, MEIO(d0 + 7)); cumprir(&j);
    jogo_bau_previa(&j, 0, &pv); assert(pv.ciclo == 1 && !pv.bonus);
    assert(jogo_bau_abrir(&j, 0, &b) && j.seq == 8);

    /* cumpriu as missoes mas nao abriu o bau no dia: o bau se perde e a sequencia quebra na virada */
    jogo_marcar_hora(&j, MEIO(d0 + 8)); cumprir(&j); assert(jogo_bau_pronto(&j) && j.seq == 8);
    jogo_marcar_hora(&j, MEIO(d0 + 9));
    assert(!jogo_bau_pronto(&j) && j.seq == 0 && jogo_ciclo_hoje(&j) == 1);

    /* faltar um dia inteiro zera a sequencia */
    Jogo k = j; k.seq = 5; k.ultimo_ok = j.dia;
    jogo_marcar_hora(&k, MEIO(j.dia + 2));
    assert(k.seq == 0);
    k.seq = 5; k.ultimo_ok = k.dia;
    jogo_marcar_hora(&k, MEIO(k.dia + 1));
    assert(k.seq == 5);

    /* contador de maquinas: comprar de verdade conta */
    { Jogo m; jogo_novo(&m, 3); jogo_marcar_hora(&m, MEIO(d0)); m.ouro = 1e6;
      for (int i = 0; i < 10; i++) jogo_comprar_gerador(&m, 0);
      double p; int t; for (int i = 0; i < 3; i++) { jogo_missao(&m, i, &t, &p, NULL); if (t == M_MAQUINAS) assert(p == 10); }
      assert(m.maq_compradas == 10);
      jogo_comprar_lote(&m, 0, 1, 3); assert(m.maq_compradas == 13); }

    /* quem ainda nao tem maquina ganha pelo menos um empurrao no bau */
    { Jogo m; jogo_novo(&m, 4); jogo_marcar_hora(&m, MEIO(d0)); cumprir(&m);
      assert(jogo_bau_abrir(&m, 0, &b) && b.ouro >= 500 && m.ouro >= 500); }

    /* salvar e carregar guarda tudo */
    uint8_t buf[SAVE_TAM];
    jogo_serializar(&k, buf);
    Jogo l; jogo_novo(&l, 2);
    assert(jogo_carregar(&l, buf, SAVE_TAM));
    assert(l.dia == k.dia && l.ultimo_ok == k.ultimo_ok && l.seq == k.seq && l.dia_feitas == k.dia_feitas && l.maq_compradas == k.maq_compradas);
    for (int i = 0; i < NTIPOS_MISSAO; i++) assert(l.dia_base[i] == k.dia_base[i]);
    buf[SAVE_TAM - 30] ^= 1; assert(!jogo_carregar(&l, buf, SAVE_TAM));           /* soma de verificacao */

    /* base maior que o contador (arquivo estragado) e corrigida */
    { Jogo m = k; m.dia_base[M_CLIQUES] = m.cliques + 1e6; uint8_t bb[SAVE_TAM]; jogo_serializar(&m, bb); Jogo n; jogo_novo(&n, 1);
      assert(jogo_carregar(&n, bb, SAVE_TAM) && n.dia_base[M_CLIQUES] <= n.cliques); }

    /* save antigo (v12) abre, sem missoes ate a primeira hora vista, e depois comeca do zero */
    { FILE *f = fopen("/tmp/t/v12.sav", "rb"); assert(f); uint8_t old[SAVE_TAM_V12]; assert(fread(old, 1, SAVE_TAM_V12, f) == SAVE_TAM_V12); fclose(f);
      Jogo n; jogo_novo(&n, 1);
      assert(jogo_carregar(&n, old, SAVE_TAM_V12));
      assert(n.ouro == 12345 && n.cliques == 777 && n.barras == 4 && n.ger[1] == 12 && n.conq[3] == 1 && n.dia == 0 && n.seq == 0);
      jogo_marcar_hora(&n, 1800000000LL + 3600);
      assert(n.dia != 0 && n.dia_nova);
      double p; for (int i = 0; i < 3; i++) { jogo_missao(&n, i, NULL, &p, NULL); assert(p == 0); }   /* o que ja tinha nao conta */
      uint8_t nb[SAVE_TAM]; jogo_serializar(&n, nb); Jogo o; jogo_novo(&o, 1); assert(jogo_carregar(&o, nb, SAVE_TAM) && o.dia == n.dia); }

    puts("missoes diarias: ok");
    return 0;
}
