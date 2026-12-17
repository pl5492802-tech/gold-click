#!/usr/bin/env python3
"""Desenha todas as artes e a fonte e grava atlas.bin + sprites.h.
So precisa rodar de novo se mudar a arte (requer Pillow); o build do console usa os arquivos prontos."""
import math, struct, os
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

# ---------- icones do Mundo de Cristal (so deste mundo, para nao lembrar o de ouro) ----------
def shard(G, x, by, w, h, c1, c2):
    G([(x - w / 2, by), (x - w / 2, by - h * .62), (x, by - h), (x, by)], c1)
    G([(x, by), (x, by - h), (x + w / 2, by - h * .62), (x + w / 2, by)], c2)
GEL1, GEL2, GEL3 = (120, 228, 252), (60, 170, 228), (215, 250, 255)
def c_martelinho(E, R, G, L):
    L([(12, 58), (38, 28)], MAD2, 7)
    G([(30, 10), (50, 8), (58, 22), (40, 34), (28, 26)], FERRO); G([(30, 10), (50, 8), (46, 16), (34, 18)], FERRO2)
    G([(6, 46), (13, 34), (20, 46), (13, 54)], GEL2); G([(13, 34), (20, 46), (13, 54)], GEL1); G(estrela(50, 48, 8, 2, 4), (255, 255, 255))
def c_lapidador(E, R, G, L):
    E((6, 38, 58, 62), (105, 112, 128)); E((10, 41, 54, 58), (150, 158, 172)); E((26, 46, 38, 54), (60, 60, 75))
    G([(16, 24), (25, 8), (39, 8), (48, 24), (32, 44)], GEL1); G([(16, 24), (48, 24), (32, 44)], GEL2)
    G([(25, 8), (32, 24), (39, 8)], GEL3); L([(16, 24), (48, 24)], (255, 255, 255), 1)
    G(estrela(54, 14, 7, 2, 4), (255, 255, 255)); G(estrela(10, 20, 5, 1.5, 4), (255, 255, 255))
def c_caverna(E, R, G, L):
    G([(2, 62), (2, 36), (14, 16), (32, 6), (50, 16), (62, 36), (62, 62)], (78, 66, 110)); G([(12, 62), (12, 42), (32, 24), (52, 42), (52, 62)], (24, 18, 42))
    shard(G, 21, 62, 12, 26, (225, 195, 245), (180, 140, 225)); shard(G, 38, 62, 13, 34, (240, 215, 255), (190, 150, 235)); shard(G, 30, 62, 9, 18, (255, 240, 255), (215, 185, 245))
def c_broca(E, R, G, L):
    R((22, 4, 42, 22), FERRO); R((22, 4, 42, 9), FERRO2); R((26, 22, 38, 28), (100, 106, 120))
    G([(32, 62), (18, 28), (46, 28)], GEL1); G([(32, 62), (32, 28), (46, 28)], GEL2)
    L([(21, 34), (41, 38)], (255, 255, 255), 2); L([(24, 44), (38, 47)], (255, 255, 255), 2); L([(28, 54), (36, 56)], (255, 255, 255), 2)
    G(estrela(54, 52, 7, 2, 4), GEL3); G(estrela(10, 44, 5, 1.5, 4), GEL3)
def c_geodo(E, R, G, L):
    E((3, 5, 61, 63), (125, 98, 78)); E((10, 12, 54, 56), (205, 170, 235)); E((17, 19, 47, 49), (125, 62, 195))
    shard(G, 24, 44, 9, 18, (235, 215, 255), (190, 150, 240)); shard(G, 33, 46, 11, 26, (245, 230, 255), (200, 165, 245)); shard(G, 42, 44, 9, 16, (235, 215, 255), (190, 150, 240))
def c_forja(E, R, G, L):
    L([(0, 36), (22, 36)], (255, 255, 255), 3)
    G([(28, 12), (46, 50), (10, 50)], (200, 238, 252)); G([(28, 22), (39, 44), (17, 44)], (130, 200, 232)); G([(28, 12), (46, 50), (28, 50)], (170, 220, 245))
    for (y1, y2, c) in ((30, 12, (255, 90, 90)), (34, 28, (255, 215, 70)), (38, 44, (90, 230, 120)), (42, 58, (90, 150, 255))): L([(38, y1), (63, y2)], c, 3)
def c_jardim(E, R, G, L):
    R((4, 52, 60, 62), (50, 130, 62)); G([(4, 52), (10, 42), (16, 52)], (70, 170, 80)); G([(48, 52), (54, 44), (60, 52)], (70, 170, 80))
    shard(G, 14, 54, 10, 22, (255, 190, 230), (225, 130, 200)); shard(G, 30, 54, 14, 42, GEL1, GEL2); shard(G, 46, 54, 11, 28, (200, 170, 255), (150, 110, 230))
    shard(G, 22, 54, 7, 14, GEL3, GEL1); shard(G, 55, 54, 7, 15, GEL3, GEL1)
def coracao(cor1, cor2, cor3, cor4):
    def f(E, R, G, L):
        H = [(32, 60), (4, 32), (4, 20), (12, 8), (24, 8), (32, 16), (40, 8), (52, 8), (60, 20), (60, 32)]
        G(H, cor2)
        G([(32, 60), (4, 32), (32, 30)], cor2); G([(32, 60), (60, 32), (32, 30)], cor4)
        G([(4, 32), (4, 20), (12, 8), (24, 8), (32, 16), (32, 30)], cor1); G([(60, 32), (60, 20), (52, 8), (40, 8), (32, 16), (32, 30)], cor3)
        G([(10, 16), (18, 11), (23, 15), (15, 22)], (255, 255, 255))
    return f
def c_lupa(E, R, G, L):
    L([(42, 42), (58, 58)], MAD, 9); E((3, 3, 49, 49), OURO3); E((8, 8, 44, 44), (170, 228, 252)); E((11, 11, 41, 41), (120, 200, 240))
    G([(14, 20), (22, 12), (31, 14), (18, 28)], (255, 255, 255))
def c_runico(E, R, G, L):
    L([(14, 60), (34, 30)], MAD2, 7); G([(16, 12), (50, 4), (60, 28), (28, 36)], (88, 88, 112)); G([(16, 12), (50, 4), (46, 12), (22, 20)], (130, 130, 156))
    L([(36, 12), (40, 28)], (110, 240, 255), 3); L([(30, 22), (46, 18)], (110, 240, 255), 3); L([(32, 28), (44, 26)], (110, 240, 255), 2)
def c_eco(E, R, G, L):
    E((2, 2, 62, 62), (70, 130, 215)); E((8, 8, 56, 56), (26, 32, 72)); E((14, 14, 50, 50), (80, 160, 235)); E((20, 20, 44, 44), (26, 32, 72))
    G([(32, 21), (41, 32), (32, 43), (23, 32)], (150, 245, 255)); G([(32, 21), (41, 32), (32, 32)], (230, 255, 255))
def c_prisma_d(E, R, G, L):
    G([(32, 4), (58, 44), (32, 44)], OURO3); G([(32, 4), (6, 44), (32, 44)], OURO2); G([(32, 4), (45, 24), (32, 44), (19, 24)], OURO)
    R((4, 44, 60, 57), OURO); R((4, 52, 60, 57), OURO3); G(estrela(54, 12, 8, 2, 4), (255, 255, 255))

# ---------- icones do Mundo de Lava ----------
ROCHA, ROCHA2, LAVA1, LAVA2, LAVA3 = (78, 66, 72), (112, 98, 104), (255, 120, 20), (255, 180, 40), (255, 235, 130)
def l_balde(E, R, G, L):
    G([(8, 20), (56, 20), (48, 60), (16, 60)], ROCHA2); G([(8, 20), (56, 20), (54, 28), (10, 28)], ROCHA); E((8, 14, 56, 28), LAVA1); E((14, 16, 50, 25), LAVA2)
    L([(14, 38), (50, 38)], ROCHA, 2); L([(18, 49), (46, 49)], ROCHA, 2); E((29, 28, 37, 40), LAVA1); E((30, 38, 36, 46), LAVA1)
def l_coletor(E, R, G, L):
    L([(8, 58), (38, 28)], MAD2, 6); E((24, 6, 62, 40), ROCHA); E((28, 10, 58, 36), LAVA1); E((33, 13, 52, 28), LAVA2); E((38, 15, 46, 21), LAVA3)
    E((10, 38, 16, 46), LAVA1)
def l_rio(E, R, G, L):
    R((0, 6, 64, 58), ROCHA); G([(0, 6), (22, 6), (30, 30), (22, 58), (0, 58)], ROCHA2)
    G([(24, 0), (40, 0), (46, 20), (36, 36), (46, 64), (28, 64), (22, 36), (32, 18)], LAVA1); G([(30, 4), (38, 4), (40, 20), (32, 36), (38, 60), (32, 60), (28, 36), (34, 18)], LAVA2)
    G(estrela(52, 18, 5, 1.5, 4), LAVA2)
def l_fornalha(E, R, G, L):
    R((8, 26, 56, 60), (150, 74, 56)); R((8, 26, 56, 32), (190, 100, 74)); R((40, 6, 52, 28), ROCHA2); E((38, 0, 54, 10), (200, 200, 205))
    for y in (38, 48): L([(8, y), (56, y)], (110, 50, 40), 1)
    E((16, 34, 40, 62), ESC); R((16, 48, 40, 60), ESC); E((20, 40, 36, 60), LAVA1); E((24, 47, 32, 60), LAVA3)
def l_geiser(E, R, G, L):
    G([(2, 60), (18, 46), (46, 46), (62, 60)], ROCHA2); G([(2, 60), (14, 52), (50, 52), (62, 60)], ROCHA)
    G([(32, 4), (42, 24), (38, 46), (26, 46), (22, 24)], LAVA1); G([(32, 12), (37, 26), (35, 46), (29, 46), (27, 26)], LAVA2)
    for x, y, r in ((12, 24, 4), (52, 20, 4), (50, 36, 3), (14, 38, 3)): E((x - r, y - r, x + r, y + r), LAVA1)
def l_dragao(E, R, G, L):
    G([(4, 40), (10, 22), (30, 14), (52, 22), (62, 40), (50, 56), (18, 56)], (160, 50, 50)); G([(6, 44), (36, 40), (60, 44), (50, 56), (18, 56)], (200, 90, 70))
    G([(14, 22), (10, 6), (24, 16)], (235, 215, 170)); G([(42, 18), (52, 4), (54, 22)], (235, 215, 170))
    L([(14, 32), (26, 34)], ESC, 3); L([(38, 34), (50, 32)], ESC, 3); E((16, 44, 22, 50), ESC); E((42, 44, 48, 50), ESC)
    E((30, 2, 38, 12), (225, 225, 230)); E((38, 4, 44, 12), (200, 200, 210))
def l_caldeirao(E, R, G, L):
    E((6, 18, 58, 34), ROCHA2); E((10, 20, 54, 31), LAVA1); E((16, 22, 48, 29), LAVA2)
    G([(4, 26), (60, 26), (56, 52), (44, 60), (20, 60), (8, 52)], ESC); L([(10, 30), (54, 30)], ROCHA2, 2)
    R((12, 56, 20, 63), ESC); R((44, 56, 52, 63), ESC)
    for x, y in ((22, 14), (34, 8), (44, 16)): E((x - 4, y - 4, x + 4, y + 4), LAVA2)
def l_vulcao(E, R, G, L):
    G([(0, 62), (20, 24), (44, 24), (64, 62)], ROCHA2); G([(32, 24), (44, 24), (64, 62), (32, 62)], ROCHA)
    G([(20, 24), (44, 24), (40, 30), (24, 30)], LAVA1); G([(27, 28), (37, 28), (42, 46), (36, 62), (27, 62), (31, 44)], LAVA1)
    E((22, 4, 42, 24), LAVA2); E((27, 9, 37, 19), LAVA3); E((8, 12, 14, 18), LAVA1); E((50, 8, 56, 14), LAVA1)
def l_luva(E, R, G, L):
    for x in (16, 25, 34, 43): R((x, 12, x + 8, 36), (190, 190, 200)); E((x, 8, x + 8, 17), (190, 190, 200))
    R((16, 30, 51, 48), (190, 190, 200)); L([(18, 40), (7, 28)], (190, 190, 200), 9); R((14, 46, 53, 60), (235, 120, 40)); R((14, 46, 53, 50), (255, 170, 60))
    for x in (20, 30, 40): L([(x, 14), (x, 28)], (140, 140, 150), 1)
def l_fole(E, R, G, L):
    G([(4, 14), (40, 22), (40, 42), (4, 50)], (170, 105, 60)); G([(4, 14), (40, 22), (40, 28), (4, 22)], (210, 140, 80))
    for x in (12, 20, 28): L([(x, 17 + (x - 4) / 8), (x, 48 - (x - 4) / 8)], (110, 66, 34), 2)
    G([(40, 28), (60, 32), (60, 36), (40, 36)], FERRO); G([(58, 30), (64, 34), (58, 38)], LAVA1); E((6, 28, 14, 38), (120, 74, 40))
def l_pavio(E, R, G, L):
    E((6, 20, 54, 62), (50, 46, 56)); E((12, 24, 30, 38), (130, 126, 146)); R((26, 14, 36, 24), (90, 86, 100))
    L([(31, 14), (36, 8), (46, 6)], (225, 205, 165), 3); G(estrela(50, 6, 9, 3, 6), LAVA2); G(estrela(50, 6, 5, 2, 6), (255, 255, 255))
def l_furia(E, R, G, L):
    G([(32, 2), (42, 16), (46, 26), (56, 34), (54, 52), (42, 62), (22, 62), (10, 52), (8, 34), (18, 24), (22, 12)], (220, 50, 30))
    G([(32, 14), (40, 28), (48, 38), (46, 52), (38, 60), (26, 60), (18, 52), (16, 38), (24, 30)], LAVA1)
    G([(32, 32), (38, 44), (36, 56), (28, 56), (26, 44)], LAVA2); G([(32, 44), (35, 54), (29, 54)], LAVA3)
def l_cristal_derretido(E, R, G, L):
    shard(G, 32, 38, 26, 34, GEL1, GEL2)
    G([(14, 38), (50, 38), (50, 44), (44, 44), (44, 54), (38, 54), (38, 44), (28, 44), (28, 60), (22, 60), (22, 44), (14, 44)], LAVA1)
    E((22, 58, 29, 64), LAVA1); E((38, 52, 45, 59), LAVA1); G(estrela(52, 12, 7, 2, 4), (255, 255, 255))
def l_nucleo(E, R, G, L):
    for i in range(8):
        a = i * math.pi / 4; L([(32 + 20 * math.cos(a), 32 + 20 * math.sin(a)), (32 + 31 * math.cos(a), 32 + 31 * math.sin(a))], LAVA2, 4)
    E((8, 8, 56, 56), ROCHA); E((13, 13, 51, 51), (210, 50, 25)); E((18, 18, 46, 46), LAVA1); E((24, 24, 40, 40), LAVA2); E((28, 28, 36, 36), LAVA3)

# ---------- icones novos: as 2 ultimas maquinas de cada mundo (antes repetiam o icone de outra maquina) ----------
def o_satelite(E, R, G, L):
    AZ = (40, 70, 140)
    R((2, 24, 22, 40), AZ); R((42, 24, 62, 40), AZ)
    for x in (7, 12, 17, 47, 52, 57): L([(x, 24), (x, 40)], OURO, 1)
    L([(2, 32), (22, 32)], OURO, 1); L([(42, 32), (62, 32)], OURO, 1)
    L([(22, 32), (26, 32)], FERRO, 2); L([(38, 32), (42, 32)], FERRO, 2)
    R((26, 20, 38, 44), OURO); R((26, 20, 38, 24), OURO2); R((26, 40, 38, 44), OURO3)
    E((29, 28, 35, 36), (255, 255, 230))
    L([(32, 20), (32, 10)], FERRO2, 2); E((28, 3, 36, 11), OURO2)
    G([(27, 44), (37, 44), (32, 54)], FERRO); E((30, 52, 34, 56), OURO2)
    G(estrela(54, 10, 6, 2, 4), (255, 255, 255)); G(estrela(9, 52, 5, 1.5, 4), (255, 255, 255)); G(estrela(55, 54, 4, 1.2, 4), (255, 255, 255))

def o_planeta_ouro(E, R, G, L):
    cx, cy = 32, 34
    arco = lambda a0, a1: [(cx + 30 * math.cos(math.radians(a)), cy + 8 * math.sin(math.radians(a))) for a in range(a0, a1 + 1, 6)]
    L(arco(180, 360), OURO3, 4)                       # parte de tras do anel
    E((9, 11, 55, 57), BORDA); E((11, 13, 53, 55), OURO3); E((11, 13, 47, 49), OURO); E((14, 15, 38, 36), OURO2)
    E((30, 36, 44, 46), OURO3); E((20, 38, 28, 45), OURO3); E((34, 22, 40, 27), OURO3)   # crateras
    G(estrela(24, 24, 6, 1.5, 4), (255, 255, 255))
    L(arco(0, 180), OURO2, 4); L(arco(0, 180), OURO, 2)   # parte da frente do anel

def o_palacio(E, R, G, L):
    R((4, 50, 60, 60), (78, 66, 110)); R((4, 50, 60, 53), (120, 106, 160))
    R((14, 32, 50, 50), (150, 200, 235)); R((14, 32, 32, 50), (190, 228, 250))
    shard(G, 9, 52, 12, 32, GEL1, GEL2); shard(G, 55, 52, 12, 32, GEL1, GEL2)
    shard(G, 20, 34, 12, 24, GEL3, GEL1); shard(G, 44, 34, 12, 24, GEL3, GEL1)
    shard(G, 32, 36, 16, 34, (240, 215, 255), (190, 150, 235))
    R((27, 40, 37, 52), (24, 18, 42)); E((27, 36, 37, 44), (24, 18, 42))
    for x in (18, 46): R((x - 2, 38, x + 2, 44), (255, 240, 160))
    G(estrela(32, 4, 6, 2, 4), (255, 255, 255)); G(estrela(8, 10, 4, 1.2, 4), (255, 255, 255)); G(estrela(57, 12, 5, 1.5, 4), (255, 255, 255))

def o_lua_cristal(E, R, G, L):
    E((6, 6, 58, 58), GEL2); E((6, 6, 46, 46), GEL1); E((8, 8, 26, 26), GEL3)
    E((22, 0, 70, 48), (0, 0, 0, 0))                    # recorta o crescente
    for p in (((10, 44), (26, 30)), ((16, 52), (38, 38)), ((8, 28), (22, 16)), ((30, 56), (44, 46))): L(list(p), (255, 255, 255), 1)
    shard(G, 50, 30, 9, 20, GEL1, GEL2); shard(G, 56, 34, 7, 12, GEL3, GEL1)
    G(estrela(48, 12, 7, 2, 4), (255, 255, 255)); G(estrela(56, 48, 5, 1.5, 4), GEL3); G(estrela(36, 52, 4, 1.2, 4), (255, 255, 255))

def l_fenix(E, R, G, L):
    VERM = (220, 50, 30)
    G([(32, 22), (4, 6), (10, 28), (1, 36), (18, 42), (29, 40)], VERM); G([(32, 24), (12, 12), (15, 28), (8, 34), (20, 38), (29, 38)], LAVA1)
    G([(32, 22), (60, 6), (54, 28), (63, 36), (46, 42), (35, 40)], VERM); G([(32, 24), (52, 12), (49, 28), (56, 34), (44, 38), (35, 38)], LAVA1)
    G([(23, 44), (41, 44), (50, 63), (32, 55), (14, 63)], VERM); G([(28, 44), (36, 44), (41, 58), (32, 51), (23, 58)], LAVA2)
    E((23, 20, 41, 50), LAVA1); E((27, 26, 37, 46), LAVA2)
    E((25, 9, 39, 26), LAVA2); G([(39, 15), (48, 19), (39, 22)], LAVA3); E((31, 14, 35, 18), ESC)
    G([(28, 10), (26, 2), (32, 8)], LAVA1); G([(32, 8), (34, 0), (37, 9)], LAVA2)

def l_nucleo_planeta(E, R, G, L):
    E((3, 3, 61, 61), (50, 40, 46)); E((5, 5, 59, 59), ROCHA); E((5, 5, 45, 45), ROCHA2)
    for p in (((12, 14), (22, 22), (20, 32)), ((50, 18), (42, 28), (46, 40)), ((30, 52), (36, 44), (28, 38))): L(list(p), LAVA1, 2)
    E((13, 13, 51, 51), (200, 50, 25)); E((19, 19, 45, 45), LAVA1); E((25, 25, 39, 39), LAVA2); E((29, 29, 35, 35), LAVA3)
    G(estrela(50, 12, 6, 2, 4), LAVA3)

def w_baleia(E, R, G, L):
    AZ, AZ2 = (50, 140, 190), (30, 100, 150)
    G([(46, 36), (58, 18), (63, 22), (56, 38), (63, 52), (58, 56), (46, 44)], AZ)
    E((2, 22, 54, 56), AZ); E((6, 40, 50, 56), (200, 235, 245)); E((2, 22, 54, 40), AZ)
    L([(4, 46), (24, 49)], AZ2, 1); E((12, 33, 17, 38), ESC); E((13, 34, 15, 36), (255, 255, 255))
    for x, y1, c in ((20, 10, (255, 110, 130)), (30, 6, (255, 170, 80)), (40, 12, (255, 110, 130))):
        L([(x, 26), (x, y1)], c, 3); L([(x, 18), (x - 5, 13)], c, 2); L([(x, 16), (x + 5, 11)], c, 2); E((x - 2, y1 - 2, x + 2, y1 + 2), c)
    G([(8, 44), (14, 56), (22, 46)], AZ2)

def w_trono(E, R, G, L):
    L([(56, 8), (56, 62)], OURO, 3); L([(50, 6), (50, 14), (62, 14), (62, 6)], OURO, 2); L([(56, 2), (56, 14)], OURO, 2)
    CO, CO2 = (60, 150, 190), (110, 205, 225)
    G([(10, 30), (14, 12), (22, 6), (32, 2), (42, 6), (50, 12), (54, 30)], CO); G([(18, 30), (20, 16), (32, 8), (44, 16), (46, 30)], CO2)
    for x in (24, 32, 40): L([(x, 30), (x, 12 if x == 32 else 16)], CO, 1)
    E((28, 1, 36, 9), (255, 241, 210))
    R((8, 34, 14, 50), (40, 110, 150)); R((50, 34, 56, 50), (40, 110, 150))
    R((12, 38, 52, 48), CO2); R((12, 48, 52, 52), CO)
    R((14, 52, 22, 62), (40, 110, 150)); R((42, 52, 50, 62), (40, 110, 150))
    E((5, 28, 15, 38), (255, 110, 130)); E((49, 28, 59, 38), (255, 110, 130))

def a_quasar(E, R, G, L):
    G([(32, 30), (23, 0), (41, 0)], (150, 120, 255)); G([(32, 30), (28, 4), (36, 4)], (235, 225, 255))
    G([(32, 34), (23, 64), (41, 64)], (150, 120, 255)); G([(32, 34), (28, 60), (36, 60)], (235, 225, 255))
    E((0, 24, 64, 42), (110, 70, 210)); E((5, 27, 59, 39), (210, 120, 240)); E((11, 29, 53, 37), (255, 190, 235))
    E((16, 16, 48, 48), (170, 140, 255)); E((20, 20, 44, 44), (230, 215, 255)); E((25, 25, 39, 39), (255, 255, 255))
    G(estrela(8, 10, 5, 1.5, 4), (255, 255, 255)); G(estrela(56, 54, 5, 1.5, 4), (255, 255, 255))

def a_multiverso(E, R, G, L):
    for cx, cy, r, cor in ((22, 24, 19, (150, 110, 255)), (43, 26, 18, (90, 210, 240)), (32, 43, 19, (255, 150, 210))):
        E((cx - r, cy - r, cx + r, cy + r), cor); E((cx - r + 3, cy - r + 3, cx + r - 3, cy + r - 3), (24, 18, 59))
    for x, y, s in ((16, 20, 6), (46, 20, 6), (32, 46, 7), (26, 32, 4), (40, 34, 4)): G(estrela(x, y, s, s / 3, 4), (255, 255, 255))
    E((29, 29, 35, 35), (255, 241, 176))

ICONES = [peneira, garimpeiro, carrinho, escavadeira, mina, refinaria, banco, portal,
          picareta(FERRO), luva, olho, picareta((190, 225, 245)), ima, relogio, braco, midas,
          picareta((90, 225, 240)), dinamite, trevo, laser, trofeu, barra,
          # 22..29: maquinas do Mundo de Cristal; 30..35: poderes de cristal
          c_martelinho, c_lapidador, c_caverna, c_broca, c_geodo, c_forja, c_jardim,
          coracao((110, 228, 252), (60, 170, 228), (90, 205, 245), (40, 140, 205)),
          picareta((235, 170, 235)), c_lupa, c_runico, c_eco, c_prisma_d,
          coracao((255, 130, 160), (190, 40, 85), (240, 90, 130), (170, 30, 75)),
          # 36..43: maquinas do Mundo de Lava; 44..49: poderes de lava
          l_balde, l_coletor, l_rio, l_fornalha, l_geiser, l_dragao, l_caldeirao, l_vulcao,
          l_luva, l_fole, l_pavio, l_furia, l_cristal_derretido, l_nucleo,
          # 50..59: as 2 ultimas maquinas de cada mundo (ouro, cristal, lava, coral, estrelas)
          o_satelite, o_planeta_ouro, o_palacio, o_lua_cristal, l_fenix, l_nucleo_planeta, w_baleia, w_trono, a_quasar, a_multiverso]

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
                 ('PEPITA', pepita()), ('BOLA', bolinha()), ('CAIXA', caixa()), ('MAO', mao()), ('MOEDA_CLARA', moeda_clara()), ('CATAVENTO', Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arte', 'catavento.png')).convert('RGBA')), ('CORAL', Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arte', 'coral_clicador.png')).convert('RGBA').resize((512, 410), Image.LANCZOS))]:
    sprites.append((nome, im))
for i, f in enumerate(ICONES):
    sprites.append(('ICONE%d' % i, icone(f)))

# mapa dos mundos (BACK): fundo de pergaminho, medalhas liberadas/trancadas e placas. Veja a pasta arte/
MAPA = ['FUNDO', 'OURO', 'CRISTAL', 'LAVA', 'CRISTAL_X', 'LAVA_X', 'PLACA1', 'PLACA2', 'PLACA3', 'PLACA2_X', 'PLACA3_X', 'LOBBY_FUNDO',
        'SAVES_FUNDO', 'SAVES_BARRA_OURO', 'SAVES_BARRA_CRISTAL', 'SAVES_BARRA_LAVA', 'SAVES_TITULO1', 'SAVES_TITULO2', 'SAVES_TITULO3',
        'SAVES_MUNDO_OURO', 'SAVES_MUNDO_CRISTAL', 'SAVES_MUNDO_LAVA', 'LOBBY_MOEDA', 'LOBBY_MAO', 'RANKING', 'CONFIG',
        'PAUSA_TOPO', 'PAUSA_LINHA', 'PAUSA_LINHA_SEL', 'PAUSA_PAINEL', 'PAUSA_BARRA'] + ['PAUSA_I%d' % i for i in range(9)] + ['ATUALIZACAO', 'ASTRO', 'SAVES_BARRA_AQUA', 'SAVES_BARRA_ASTRO', 'CATAVENTO_PAU', 'CATAVENTO_HELICE', 'CREDITOS']
import os
for n in MAPA:
    _im = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arte', 'mapa_%s.png' % n.lower())).convert('RGBA')
    if _im.width > 1024:   # o atlas tem 1024 de largura: maior que isso vira listras (clamp da GPU)
        _im = _im.resize((1024, round(_im.height * 1024 / _im.width)), Image.LANCZOS)
    sprites.append(('MAPA_' + n, _im))

CHARS = [chr(c) for c in range(32, 127)] + list('ÁÀÂÃÉÊÍÓÔÕÚÇáàâãéêíóôõúçÑñ¡¿Üüºª')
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
    h.write('enum { %s, S_ICONES = S_CORAL + 1, S_MAPA = S_ICONES + %d, %s, S_TOTAL };\n' % (', '.join('S_' + n for n, _ in sprites[:11]), len(ICONES),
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
