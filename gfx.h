/* Desenho. gfx_quad e da plataforma (gfx_xbox.c no console); o resto esta em desenho.c. */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include "sprites.h"
/* cantos: cima-esq, cima-dir, baixo-esq, baixo-dir, em pixels de uma tela 1280x720 */
void gfx_quad(const float p[4][2], float u0, float v0, float u1, float v1, uint32_t argb);

void spr(int id, float x, float y, float w, float h, uint32_t argb);
void spr_rot(int id, float cx, float cy, float lado, float ang, uint32_t argb);
void ret(float x, float y, float w, float h, uint32_t argb);
void caixa(float x, float y, float w, float h, float raio, uint32_t argb);
float txt_larg(float px, const char *s);
/* alinhamento: 0 esquerda, 1 centro, 2 direita; y e o topo da linha */
void txt(float x, float y, float px, uint32_t argb, int alinhar, const char *s);
#endif
