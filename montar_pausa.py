#!/usr/bin/env python3
"""Corta a arte do menu de pausa (pausa_original.png) em pecas: arte/mapa_pausa_*.png.
O texto fica de fora: o jogo escreve por cima (idioma, ligado/desligado, estatisticas)."""
import os, numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as ndi
AQUI = os.path.dirname(os.path.abspath(__file__))
SC = 0.50                                   # escala da arte na tela de 1280x720 (9 linhas)
im = Image.open(os.path.join(AQUI, 'arte', 'pausa_original.png')).convert('RGB')
a = np.asarray(im).astype(int)
bg = (a.max(2) - a.min(2) < 22) & (a.min(2) > 150)      # o "xadrez" de transparencia desenhado na imagem
lab, _ = ndi.label(bg)
borda = (set(lab[0]) | set(lab[-1]) | set(lab[:, 0]) | set(lab[:, -1])) - {0}
fora = np.isin(lab, list(borda))
fora = ndi.binary_dilation(fora, iterations=1)           # come 1px de franja clara
alfa = Image.fromarray(np.where(fora, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))
rgba = im.convert('RGBA'); rgba.putalpha(alfa)
R = np.asarray(rgba).copy()

TOPO = [310, 407, 494, 578, 662, 743, 827, 908]          # onde comeca cada linha (contorno escuro)
X0, X1 = 205, 1000                                       # largura do menu

def limpar_linha(y0, y1, xa, xb, col):                   # apaga icone/texto repetindo uma coluna limpa
    for x in range(xa, xb): R[y0:y1, x] = R[y0:y1, col]

def salvar(arr, nome, caixa):
    x0, y0, x1, y1 = caixa
    img = Image.fromarray(arr[y0:y1, x0:x1].astype(np.uint8), 'RGBA')
    img = img.resize((round(img.width * SC), round(img.height * SC)), Image.LANCZOS)
    img.save(os.path.join(AQUI, 'arte', 'mapa_pausa_%s.png' % nome)); return img.size

orig = R.copy()

def limpar(arr, y0, y1, xa, xb, ca, cb):
    """apaga o que ha entre xa e xb misturando duas colunas limpas (ca a esquerda, cb a direita)"""
    for x in range(xa, xb):
        k = (x - xa) / max(1, xb - xa - 1)
        arr[y0:y1, x] = (arr[y0:y1, ca] * (1 - k) + arr[y0:y1, cb] * k).round()

ICO = ['continuar', 'salvar', 'sons', 'musica', 'vibracao', 'mapa', 'idioma', 'sair']
for i, t in enumerate(TOPO):
    y0, y1 = t - 2, t + (100 if i == 0 else 88)
    sem = orig.copy(); limpar(sem, y0, y1, 262, 946, 450, 450)
    d = np.abs(orig[y0:y1, 280:425, :3].astype(int) - sem[y0:y1, 280:425, :3].astype(int)).max(2)
    ic = orig[y0:y1, 280:425].copy(); ic[..., 3] = np.clip((d - 14) * 8, 0, 255)
    if i == 0:                      # triangulo: preenche por dentro do contorno escuro
        cheio = ndi.binary_fill_holes(ic[..., :3].max(2) < 90)
        ic[..., 3] = np.where(cheio, 255, ic[..., 3])
    img = Image.fromarray(ic.astype(np.uint8), 'RGBA'); img = img.crop(img.getbbox())
    base = Image.new('RGBA', (150, 100), (0, 0, 0, 0)); base.paste(img, ((150 - img.width) // 2, (100 - img.height) // 2))
    base = base.resize((round(150 * SC), round(100 * SC)), Image.LANCZOS)
    base.save(os.path.join(AQUI, 'arte', 'mapa_pausa_i%d.png' % i))
    if i in (0, 1): R[:] = sem if False else R; limpar(R, y0, y1, 262, 946, 450, 450)
print('linha_sel', salvar(R, 'linha_sel', (X0, TOPO[0] - 4, X1, TOPO[0] + 100)))
print('linha', salvar(R, 'linha', (X0, TOPO[1] - 2, X1, TOPO[1] + 88)))
print('topo', salvar(orig, 'topo', (100, 0, 1105, 312)))
P0, P1 = 990, 1182                       # painel: apaga o texto repetindo uma faixa limpa
pn = orig.copy(); faixa = pn[P0:P1, 478:486].copy()
for x in range(490, 956): pn[P0:P1, x] = faixa[:, (x - 490) % 8]
print('painel', salvar(pn, 'painel', (X0, P0, X1, P1)))
bb = orig.copy(); fa = bb[1195:1265, 398:406].copy()      # barra: apaga "Escolher" e "Voltar"
for x in range(412, 600): bb[1195:1265, x] = fa[:, (x - 412) % 8]
fb = bb[1195:1265, 742:750].copy()
for x in range(752, 905): bb[1195:1265, x] = fb[:, (x - 752) % 8]
print('barra', salvar(bb, 'barra', (250, 1178, 955, 1290)))

# ---- icone do ranking (trofeu branco com contorno escuro, no mesmo estilo dos outros) ----
from PIL import ImageDraw
Kt = 4
m = Image.new('L', (150 * Kt, 100 * Kt), 0); d = ImageDraw.Draw(m)
cx = 75
def Q(*v): return [x * Kt for x in v]
d.polygon([(x * Kt, y * Kt) for x, y in [(cx - 27, 16), (cx + 27, 16), (cx + 24, 42), (cx + 12, 56), (cx - 12, 56), (cx - 24, 42)]], fill=255)
d.ellipse(Q(cx - 40, 20, cx - 18, 44), outline=255, width=6 * Kt)
d.ellipse(Q(cx + 18, 20, cx + 40, 44), outline=255, width=6 * Kt)
d.rectangle(Q(cx - 5, 55, cx + 5, 66), fill=255)
d.rounded_rectangle(Q(cx - 21, 65, cx + 21, 77), radius=3 * Kt, fill=255)
contorno = m.filter(ImageFilter.MaxFilter(4 * Kt + 1))
ic = Image.new('RGBA', m.size, (0, 0, 0, 0))
ic.paste(Image.new('RGBA', m.size, (42, 21, 0, 255)), mask=contorno)
ic.paste(Image.new('RGBA', m.size, (255, 250, 238, 255)), mask=m)
est = []                                                   # estrelinha dourada no copo
import math
for k in range(10):
    r = 9 if k % 2 == 0 else 4; ang = -math.pi / 2 + k * math.pi / 5
    est.append(((cx + r * math.cos(ang)) * Kt, (33 + r * math.sin(ang)) * Kt))
ImageDraw.Draw(ic).polygon(est, fill=(235, 160, 20, 255))
ic = ic.resize((round(150 * SC), round(100 * SC)), Image.LANCZOS)
ic.save(os.path.join(AQUI, 'arte', 'mapa_pausa_i8.png'))
