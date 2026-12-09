#include <math.h>
#include "gfx.h"

static void reto(float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t c)
{
    const float p[4][2] = { { x, y }, { x + w, y }, { x, y + h }, { x + w, y + h } };
    gfx_quad(p, u0 / ATLAS_W, v0 / ATLAS_H, u1 / ATLAS_W, v1 / ATLAS_H, c);
}

void spr(int id, float x, float y, float w, float h, uint32_t c)
{
    const Sprite *s = &SPR[id];
    reto(x, y, w, h, s->x, s->y, s->x + s->w, s->y + s->h, c);
}

void spr_rot(int id, float cx, float cy, float lado, float ang, uint32_t c)
{
    const Sprite *s = &SPR[id];
    float co = cosf(ang) * lado / 2, se = sinf(ang) * lado / 2;
    const float p[4][2] = { { cx - co + se, cy - se - co }, { cx + co + se, cy + se - co },
                            { cx - co - se, cy - se + co }, { cx + co - se, cy + se + co } };
    gfx_quad(p, (float)s->x / ATLAS_W, (float)s->y / ATLAS_H,
             (float)(s->x + s->w) / ATLAS_W, (float)(s->y + s->h) / ATLAS_H, c);
}

void ret(float x, float y, float w, float h, uint32_t c)
{
    const Sprite *s = &SPR[S_BRANCO];
    reto(x, y, w, h, s->x + 3, s->y + 3, s->x + 5, s->y + 5, c);
}

/* retangulo de cantos redondos, em 9 partes */
void caixa(float x, float y, float w, float h, float r, uint32_t c)
{
    const Sprite *s = &SPR[S_CAIXA];
    if (w < 2 * r) r = w / 2;
    if (h < 2 * r) r = h / 2;
    const float xs[4] = { x, x + r, x + w - r, x + w }, ys[4] = { y, y + r, y + h - r, y + h };
    const float us[4] = { s->x, s->x + 13, s->x + s->w - 13, s->x + s->w };
    const float vs[4] = { s->y, s->y + 13, s->y + s->h - 13, s->y + s->h };
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            if (xs[i + 1] > xs[i] && ys[j + 1] > ys[j])
                reto(xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], us[i], vs[j], us[i + 1], vs[j + 1], c);
}

static int proximo(const unsigned char **s)   /* UTF-8 ate U+07FF -> indice do glifo */
{
    unsigned c = *(*s)++;
    if (c >= 0xC0 && **s) c = (c & 31) << 6 | (*(*s)++ & 63);
    if (c >= 32 && c < 127) return (int)c - 32;
    for (int i = 95; i < NCHARS; i++)
        if (CODIGOS[i] == c) return i;
    return '?' - 32;
}

static int fonte_de(float px) { return px > 28; }

float txt_larg(float px, const char *s)
{
    int f = fonte_de(px);
    float e = px / FONTE_PX[f], w = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p;) w += GLIFO[f][proximo(&p)].adv * e;
    return w;
}

void txt(float x, float y, float px, uint32_t argb, int alinhar, const char *s)
{
    int f = fonte_de(px);
    float e = px / FONTE_PX[f];
    if (alinhar) x -= txt_larg(px, s) / (alinhar == 1 ? 2 : 1);
    x = floorf(x + 0.5f);
    y = floorf(y + 0.5f);
    for (const unsigned char *p = (const unsigned char *)s; *p;) {
        const Glifo *g = &GLIFO[f][proximo(&p)];
        reto(x - 2 * e, y - e, g->w * e, g->h * e, g->x, g->y, g->x + g->w, g->y + g->h, argb);
        x += g->adv * e;
    }
}
