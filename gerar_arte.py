#!/usr/bin/env python3
"""Desenha todas as artes e a fonte e grava atlas.bin + sprites.h.
So precisa rodar de novo se mudar a arte (requer Pillow); o build do console usa os arquivos prontos."""
import math, struct
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

K = 4  # desenha 4x maior e reduz, para bordas suaves
FONTE = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'

def tela(w, h=None):
    im = Image.new('RGBA', (w * K, (h or w) * K), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)

def fim(im):
    return im.resize((im.width // K, im.height // K), Image.LANCZOS)

def S(*v): return [x * K for x in v]
def P(pts): return [(x * K, y * K) for x, y in pts]
OURO, OURO2, OURO3, BORDA = (255, 205, 50), (255, 235, 130), (205, 140, 20), (110, 66, 8)

def estrela(cx, cy, r1, r2, n=5, a0=-math.pi / 2):
    return [(cx + (r1 if i % 2 == 0 else r2) * math.cos(a0 + i * math.pi / n),
             cy + (r1 if i % 2 == 0 else r2) * math.sin(a0 + i * math.pi / n)) for i in range(2 * n)]

def moeda(n=384):
    im, d = tela(n); c = n / 2
    def disco(r, cor, dy=0): d.ellipse(S(c - r, c - r + dy, c + r, c + r + dy), fill=cor)
    disco(188, BORDA); disco(180, OURO3)
    for i in range(72):                     # serrilhado
        a = i * math.tau / 72
        d.line(P([(c + 164 * math.cos(a), c + 164 * math.sin(a)), (c + 179 * math.cos(a), c + 179 * math.sin(a))]), fill=(150, 96, 12), width=4 * K)
    disco(162, OURO2); disco(154, OURO3, 3); disco(148, OURO)
    for r in range(140, 0, -4):             # luz vinda de cima e da esquerda
        t = 1 - r / 140
        x, y = c - 40 * t, c - 46 * t
        d.ellipse(S(x - r, y - r, x + r, y + r), fill=(255, int(197 + 40 * t), int(40 + 80 * t)))
    d.polygon(P(estrela(c + 5, c + 12, 100, 43)), fill=(180, 115, 10))
    d.polygon(P(estrela(c, c + 5, 100, 43)), fill=(255, 245, 165))
    d.polygon(P(estrela(c, c + 9, 76, 33)), fill=(250, 190, 35))
    for i in range(24):                     # pontinhos na borda interna
        a = i * math.tau / 24
        x, y = c + 128 * math.cos(a), c + 128 * math.sin(a)
        d.ellipse(S(x - 5, y - 5, x + 5, y + 5), fill=(190, 125, 15))
        d.ellipse(S(x - 5, y - 7, x + 3, y + 1), fill=(255, 240, 160))
    brilho = Image.new('RGBA', im.size, (0, 0, 0, 0))
    ImageDraw.Draw(brilho).arc(S(c - 136, c - 136, c + 136, c + 136), 195, 255, fill=(255, 255, 255, 200), width=13 * K)
    im.alpha_composite(brilho.filter(ImageFilter.GaussianBlur(2 * K)))
    return fim(im)

def radial(n, forca):
    a = Image.new('L', (n, n))
    for y in range(n):
        for x in range(n):
            r = math.hypot(x + .5 - n / 2, y + .5 - n / 2) / (n / 2)
            a.putpixel((x, y), int(255 * max(0, 1 - r) ** forca))
    im = Image.new('RGBA', (n, n), (255, 255, 255, 0)); im.putalpha(a); return im

def raios(n=256):
    a = Image.new('L', (n * K, n * K)); d = ImageDraw.Draw(a)
    for i in range(14):
        d.pieslice([0, 0, n * K - 1, n * K - 1], i * 360 / 14, i * 360 / 14 + 11, fill=255)
    a = a.resize((n, n), Image.LANCZOS).filter(ImageFilter.GaussianBlur(1.5))
    a = ImageChops.multiply(a, radial(n, 0.8).split()[3])
    im = Image.new('RGBA', (n, n), (255, 255, 255, 0)); im.putalpha(a); return im

def pepita(n=128):
    im, d = tela(n)
    d.polygon(P([(14, 72), (30, 34), (62, 18), (96, 26), (118, 60), (104, 100), (66, 114), (30, 104)]), fill=BORDA)
    d.polygon(P([(20, 72), (34, 40), (62, 24), (93, 31), (111, 61), (99, 95), (65, 108), (33, 99)]), fill=OURO)
    d.polygon(P([(34, 40), (62, 24), (60, 56), (30, 66)]), fill=OURO2)
    d.polygon(P([(60, 56), (93, 31), (111, 61), (82, 72)]), fill=(235, 170, 30))
    d.polygon(P([(82, 72), (111, 61), (99, 95), (65, 108)]), fill=OURO3)
    d.polygon(P(estrela(46, 44, 15, 3, 4)), fill=(255, 255, 255))
    return fim(im)

def bolinha(n=32):
    im, d = tela(n); d.ellipse(S(1, 1, n - 1, n - 1), fill=(255, 255, 255)); return fim(im)

def caixa(n=32):   # retangulo de cantos redondos (esticado em 9 partes)
    im, d = tela(n); d.rounded_rectangle(S(0, 0, n, n) , radius=12 * K, fill=(255, 255, 255)); return fim(im)

# ---------- icones 64x64 ----------
MAD, MAD2, FERRO, FERRO2, ESC = (150, 96, 50), (196, 134, 72), (150, 158, 170), (205, 212, 222), (45, 38, 40)

def icone(f):
    im, d = tela(64)
    E = lambda b, c, **k: d.ellipse(S(*b), fill=c, **k)
    R = lambda b, c: d.rectangle(S(*b), fill=c)
    G = lambda pts, c: d.polygon(P(pts), fill=c)
    L = lambda pts, c, w: d.line(P(pts), fill=c, width=w * K, joint='curve')
    f(E, R, G, L)
    return fim(im)

def peneira(E, R, G, L):
    E((4, 18, 60, 52), MAD); E((10, 22, 54, 44), (90, 110, 135))
    for x in range(16, 52, 9): L([(x, 25), (x, 42)], (170, 180, 195), 1)
    for x, y in ((22, 32), (34, 28), (41, 37), (28, 38)): E((x - 4, y - 3, x + 4, y + 3), OURO)
def garimpeiro(E, R, G, L):
    R((18, 40, 46, 62), (60, 100, 170)); E((20, 20, 44, 46), (235, 180, 135)); G([(18, 38), (32, 56), (46, 38), (32, 42)], (120, 75, 40))
    E((14, 6, 50, 34), OURO); R((14, 20, 50, 25), OURO3); E((28, 9, 36, 17), (255, 255, 220)); E((25, 30, 29, 34), ESC); E((35, 30, 39, 34), ESC)
def carrinho(E, R, G, L):
    for x, y in ((20, 22), (32, 17), (44, 23), (28, 26), (38, 27)): E((x - 8, y - 8, x + 8, y + 8), OURO)
    G([(6, 26), (58, 26), (50, 48), (14, 48)], FERRO); R((6, 26, 58, 31), FERRO2)
    for x in (20, 44): E((x - 9, 43, x + 9, 61), ESC); E((x - 3, 49, x + 3, 55), FERRO2)
def escavadeira(E, R, G, L):
    R((6, 46, 42, 58), ESC); [E((x, 48, x + 8, 56), FERRO) for x in (9, 20, 31)]
    R((10, 28, 36, 46), OURO); R((14, 14, 30, 30), OURO3); R((17, 17, 27, 28), (150, 215, 245))
    L([(32, 34), (46, 16), (55, 36)], OURO, 6); G([(47, 34), (62, 34), (58, 48), (48, 44)], FERRO2)
def mina(E, R, G, L):
    G([(2, 60), (22, 14), (40, 6), (62, 60)], (120, 92, 70)); G([(18, 60), (18, 36), (32, 28), (46, 36), (46, 60)], ESC)
    R((16, 32, 21, 60), MAD2); R((43, 32, 48, 60), MAD2); R((14, 28, 50, 34), MAD)
    for x, y in ((26, 52), (36, 54), (31, 48)): E((x - 5, y - 4, x + 5, y + 4), OURO)
def refinaria(E, R, G, L):
    R((8, 30, 56, 60), (170, 80, 60)); R((12, 8, 22, 30), FERRO); R((26, 16, 36, 30), FERRO)
    for x, y, r in ((18, 7, 5), (34, 12, 4)): E((x - r, y - r, x + r, y + r), (220, 220, 225))
    E((20, 36, 44, 62), ESC); R((20, 49, 44, 60), ESC); E((25, 44, 39, 60), (255, 140, 30)); E((28, 50, 36, 60), OURO2)
def banco(E, R, G, L):
    G([(4, 22), (32, 4), (60, 22)], (235, 232, 215)); R((6, 22, 58, 27), (190, 185, 170))
    for x in (10, 23, 36, 49): R((x, 29, x + 6, 50), (235, 232, 215))
    R((6, 50, 58, 55), (190, 185, 170)); R((3, 55, 61, 61), (235, 232, 215)); E((25, 9, 39, 23), OURO)
def portal(E, R, G, L):
    E((8, 2, 56, 62), OURO3); E((13, 8, 51, 56), (70, 30, 120)); E((19, 16, 45, 48), (140, 70, 210)); E((26, 24, 38, 40), (220, 180, 255))
    for x, y in ((18, 14), (46, 46), (44, 16)): G(estrela(x, y, 7, 2, 4), (255, 255, 255))

def picareta(cab):
    def f(E, R, G, L):
        L([(14, 56), (44, 22)], MAD2, 8)
        G([(10, 14), (28, 6), (48, 12), (58, 30), (56, 46), (48, 30), (38, 20), (26, 14)], cab)
        L([(18, 12), (40, 13), (52, 28)], (255, 255, 255), 2)
    return f
def luva(E, R, G, L):
    for x in (16, 25, 34, 43): d_x = x; R((d_x, 12, d_x + 8, 36), (215, 70, 60)); E((x, 8, x + 8, 17), (215, 70, 60))
    R((16, 30, 51, 48), (215, 70, 60)); L([(18, 40), (7, 28)], (215, 70, 60), 9); R((18, 48, 49, 60), (235, 235, 235))
def olho(E, R, G, L):
    G([(4, 32), (18, 18), (32, 13), (46, 18), (60, 32), (46, 46), (32, 51), (18, 46)], (240, 240, 245))
    E((19, 19, 45, 45), OURO3); E((24, 24, 40, 40), ESC); E((26, 26, 32, 32), (255, 255, 255))
def ima(E, R, G, L):
    E((8, 4, 56, 52), (220, 55, 55)); E((23, 19, 41, 37), (0, 0, 0, 0)); R((8, 28, 56, 60), (0, 0, 0, 0))
    R((8, 28, 23, 46), (220, 55, 55)); R((41, 28, 56, 46), (220, 55, 55)); R((8, 46, 23, 58), FERRO2); R((41, 46, 56, 58), FERRO2)
def relogio(E, R, G, L):
    E((6, 6, 58, 58), OURO3); E((11, 11, 53, 53), (245, 242, 230)); L([(32, 17), (32, 32), (44, 38)], ESC, 5)
def braco(E, R, G, L):
    R((8, 50, 36, 60), ESC); L([(22, 52), (16, 28), (40, 14)], FERRO, 9)
    for x, y in ((22, 52), (16, 28), (40, 14)): E((x - 7, y - 7, x + 7, y + 7), OURO)
    L([(40, 14), (56, 18), (56, 30)], FERRO2, 5); L([(40, 14), (46, 28), (52, 33)], FERRO2, 5)
def midas(E, R, G, L):
    G([(8, 20), (20, 32), (32, 10), (44, 32), (56, 20), (52, 50), (12, 50)], OURO); R((12, 50, 52, 58), OURO3)
    for x, y in ((8, 19), (32, 10), (56, 19)): E((x - 5, y - 5, x + 5, y + 5), OURO2)
    E((27, 36, 37, 46), (220, 55, 80))
def dinamite(E, R, G, L):
    for x in (12, 26, 40): R((x, 18, x + 12, 60), (210, 50, 45)); R((x + 2, 20, x + 5, 58), (245, 110, 100))
    R((10, 34, 54, 42), ESC); L([(32, 18), (36, 8), (46, 8)], (220, 200, 160), 3); G(estrela(49, 8, 10, 4, 6), OURO)
def trevo(E, R, G, L):
    L([(33, 34), (36, 50), (46, 60)], (90, 140, 40), 5)
    for x, y in ((21, 20), (43, 20), (21, 42), (43, 42)): E((x - 13, y - 13, x + 13, y + 13), OURO)
    E((24, 23, 40, 39), OURO2)
def laser(E, R, G, L):
    R((18, 4, 46, 22), FERRO); R((24, 22, 40, 30), FERRO2); L([(32, 30), (32, 56)], (90, 230, 255), 7); L([(32, 30), (32, 56)], (255, 255, 255), 2)
    G(estrela(32, 54, 14, 4, 6), (170, 245, 255))
def trofeu(E, R, G, L):
    E((6, 12, 26, 34), OURO3); E((38, 12, 58, 34), OURO3); E((12, 17, 22, 28), (0, 0, 0, 0)); E((42, 17, 52, 28), (0, 0, 0, 0))
    R((17, 6, 47, 24), OURO); E((17, 8, 47, 42), OURO); R((28, 40, 36, 52), OURO3); R((18, 52, 46, 60), MAD); G(estrela(32, 22, 11, 5), OURO2)
def barra(E, R, G, L):
    G([(4, 50), (14, 28), (50, 28), (60, 50)], OURO3); G([(14, 28), (22, 18), (42, 18), (50, 28)], OURO2); G([(14, 32), (50, 32), (55, 46), (9, 46)], OURO)

ICONES = [peneira, garimpeiro, carrinho, escavadeira, mina, refinaria, banco, portal,
          picareta(FERRO), luva, olho, picareta((190, 225, 245)), ima, relogio, braco, midas,
          picareta((90, 225, 240)), dinamite, trevo, laser, trofeu, barra]

def mao(n=128):
    im, d = tela(n)
    def bloco(b, r, cor): d.rounded_rectangle(S(*b), radius=r * K, fill=cor)
    partes = [((40, 6, 62, 84), 11), ((60, 46, 80, 90), 10), ((78, 52, 97, 92), 9), ((94, 58, 112, 94), 9),
              ((40, 62, 112, 108), 20), ((18, 62, 50, 82), 10), ((28, 70, 60, 102), 14)]
    for b, r in partes: bloco((b[0] - 4, b[1] - 4, b[2] + 4, b[3] + 4), r + 4, (60, 40, 40))
    for b, r in partes: bloco(b, r, (255, 244, 232))
    for x in (61, 79, 95): d.line(P([(x, 62), (x, 80)]), fill=(190, 160, 150), width=3 * K)
    bloco((46, 104, 108, 126), 6, (60, 40, 40)); bloco((50, 108, 104, 122), 4, (60, 110, 200))
    return fim(im)

def moeda_clara():
    im = moeda()
    cinza = im.convert('L').point(lambda v: max(0, min(255, int(25 + 230 * (max(0, v - 80) / 165.0) ** 1.05))))
    return Image.merge('RGBA', (cinza, cinza, cinza, im.split()[3]))

sprites = []
branco = Image.new('RGBA', (8, 8), (255, 255, 255, 255))
for nome, im in [('BRANCO', branco), ('MOEDA', moeda()), ('RAIOS', raios()), ('BRILHO', radial(128, 1.6)),
                 ('PEPITA', pepita()), ('BOLA', bolinha()), ('CAIXA', caixa()), ('MAO', mao()), ('MOEDA_CLARA', moeda_clara())]:
    sprites.append((nome, im))
for i, f in enumerate(ICONES):
    sprites.append(('ICONE%d' % i, icone(f)))

# mapa dos mundos (BACK): fundo de pergaminho, medalhas liberadas/trancadas e placas. Veja a pasta arte/
MAPA = ['FUNDO', 'OURO', 'CRISTAL', 'LAVA', 'CRISTAL_X', 'LAVA_X', 'PLACA1', 'PLACA2', 'PLACA3', 'PLACA2_X', 'PLACA3_X', 'LOBBY_FUNDO',
        'SAVES_FUNDO', 'SAVES_BARRA_OURO', 'SAVES_BARRA_CRISTAL', 'SAVES_BARRA_LAVA', 'SAVES_TITULO1', 'SAVES_TITULO2', 'SAVES_TITULO3',
        'SAVES_MUNDO_OURO', 'SAVES_MUNDO_CRISTAL', 'SAVES_MUNDO_LAVA', 'LOBBY_MOEDA', 'LOBBY_MAO']
import os
for n in MAPA:
    sprites.append(('MAPA_' + n, Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arte', 'mapa_%s.png' % n.lower())).convert('RGBA')))

CHARS = [chr(c) for c in range(32, 127)] + list('ÁÀÂÃÉÊÍÓÔÕÚÇáàâãéêíóôõúçÑñ¡¿Üü')
TAMS = (22, 46)
glifos = []
for t in TAMS:
    f = ImageFont.truetype(FONTE, t)
    asc, desc = f.getmetrics()
    for c in CHARS:
        adv = round(f.getlength(c))
        im = Image.new('L', (adv + 4, asc + desc + 2), 0)
        ImageDraw.Draw(im).text((2, 1), c, font=f, fill=255)
        g = Image.new('RGBA', im.size, (255, 255, 255, 0)); g.putalpha(im)
        glifos.append((adv, g))

# empacota em prateleiras, os mais altos primeiro
W = 1024
todos = [im for _, im in sprites] + [g for _, g in glifos]
pos = [None] * len(todos)
x = y = alt = 0
for i in sorted(range(len(todos)), key=lambda i: -todos[i].height):
    im = todos[i]
    if x + im.width + 2 > W: x, y, alt = 0, y + alt + 2, 0
    pos[i] = (x, y); x += im.width + 2; alt = max(alt, im.height)
H = (y + alt + 31) // 32 * 32
atlas = Image.new('RGBA', (W, H), (255, 255, 255, 0))
for im, p in zip(todos, pos): atlas.paste(im, p)

# "ATL2", largura, altura, depois blocos (repeticoes-1, A, R, G, B)
saida = bytearray(b'ATL2' + struct.pack('>HH', W, H))
raw = atlas.tobytes()
i, total = 0, W * H
while i < total:
    px = raw[i * 4:i * 4 + 4]; n = 1
    while n < 256 and i + n < total and raw[(i + n) * 4:(i + n) * 4 + 4] == px: n += 1
    saida += bytes((n - 1, px[3], px[0], px[1], px[2])); i += n
open('atlas.bin', 'wb').write(saida)

with open('sprites.h', 'w', encoding='utf-8') as h:
    h.write('/* gerado por gerar_arte.py */\n#ifndef SPRITES_H\n#define SPRITES_H\n#include <stdint.h>\n')
    h.write('#define ATLAS_W %d\n#define ATLAS_H %d\n' % (W, H))
    h.write('typedef struct { uint16_t x, y, w, h; } Sprite;\n')
    h.write('enum { %s, S_ICONES, S_MAPA = S_ICONES + %d, %s, S_TOTAL };\n' % (', '.join('S_' + n for n, _ in sprites[:9]), len(ICONES),
            ', '.join(('S_MAPA_' + n) + (' = S_MAPA' if k == 0 else '') for k, n in enumerate(MAPA))))
    h.write('static const Sprite SPR[S_TOTAL] = {\n')
    for (n, im), p in zip(sprites, pos): h.write('    {%d,%d,%d,%d},\n' % (*p, *im.size))
    h.write('};\n#define NCHARS %d\n#define NTAMS 2\nstatic const uint16_t FONTE_PX[NTAMS] = {%d, %d};\n' % (len(CHARS), *TAMS))
    h.write('static const uint16_t CODIGOS[NCHARS] = {%s};\n' % ','.join(str(ord(c)) for c in CHARS))
    h.write('typedef struct { uint16_t x, y, w, h, adv; } Glifo;\nstatic const Glifo GLIFO[NTAMS][NCHARS] = {\n')
    k = len(sprites)
    for t in range(2):
        h.write(' {\n')
        for c in range(len(CHARS)):
            adv, g = glifos[t * len(CHARS) + c]
            h.write('  {%d,%d,%d,%d,%d},\n' % (*pos[k], *g.size, adv)); k += 1
        h.write(' },\n')
    h.write('};\n#endif\n')
print(W, H, len(saida))
