"""Gera vistas PROVISORIAS (esquerda, direita, tras) em 960x540, claras e escuras.
Sao blocos de cor com as cores medias da cabine. Trocar pela arte final quando chegar:
os nomes dos arquivos continuam os mesmos (assets/views/*.ppm).
Rodar a partir da raiz do projeto: python3 tools/make_views_placeholder.py"""
import os
from PIL import Image, ImageDraw

W, H = 960, 540
os.makedirs('assets/views', exist_ok=True)
WALL_L, WALL_R, FLOOR = (86, 78, 75), (53, 40, 27), (87, 69, 51)

def base(wall, floor_c=FLOOR):
    im = Image.new('RGB', (W, H), wall)
    d = ImageDraw.Draw(im)
    d.polygon([(0, 380), (W, 380), (W, H), (0, H)], fill=floor_c)
    d.rectangle([0, 0, W, 40], fill=(12, 10, 9))        # teto escuro (faixa)
    return im, d

def esquerda():
    im, d = base(WALL_L)
    d.rectangle([200, 90, 520, 330], fill=(148, 115, 75))   # janela (luar quente)
    for y in range(90, 331, 22):                              # persiana: ripas
        d.rectangle([200, y, 520, y + 9], fill=(120, 96, 62))
    d.rectangle([600, 250, 660, 380], fill=(40, 60, 40))      # garrafa (verde escuro)
    d.rectangle([622, 210, 638, 250], fill=(40, 60, 40))
    d.rectangle([640, 300, 880, 360], fill=(60, 48, 36))      # arquivo
    return im

def direita():
    im, d = base(WALL_R)
    d.rectangle([330, 80, 600, 380], fill=(59, 37, 22))       # porta
    d.rectangle([420, 240, 430, 250], fill=(180, 150, 90))    # maçaneta
    d.rectangle([90, 130, 250, 330], fill=(35, 28, 22))       # armário
    d.rectangle([120, 200, 220, 210], fill=(70, 60, 48))
    d.rectangle([660, 150, 760, 210], fill=(90, 80, 70))      # mapa 2
    return im

def tras():
    im, d = base(WALL_L)
    d.rectangle([250, 110, 520, 300], fill=(150, 140, 120))   # quadro de avisos
    for y in range(140, 290, 30):
        d.rectangle([280, y, 490, y + 6], fill=(110, 100, 88))
    d.rectangle([650, 260, 690, 400], fill=(150, 30, 30))     # extintor (vermelho de perigo)
    d.rectangle([700, 330, 800, 380], fill=(55, 45, 35))      # cadeira
    return im

def escura(im):
    return Image.eval(im, lambda v: int(v * 0.35))

def salvar(im, nome):
    with open(f'assets/views/{nome}.ppm', 'wb') as f:
        f.write(b'P6\n960 540\n255\n')
        f.write(im.tobytes())

for nome, fn in [('esq', esquerda), ('dir', direita), ('tras', tras)]:
    clara = fn()
    salvar(clara, f'{nome}_clara')
    salvar(escura(clara), f'{nome}_escura')
print('views ok')
