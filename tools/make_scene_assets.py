"""Gera os recursos 2D da cabine a partir das imagens enviadas.
- assets/cabine.ppm: cenario da cabine (960x540, sem objetos)
- assets/sprites/*.rgba: itens usaveis (normal e com borda branca) e icone do botao A
Formato .rgba: int32 largura, int32 altura (little endian), depois RGBA 8 bits.
Rodar a partir da raiz do projeto: python3 tools/make_scene_assets.py"""
import os, struct
import numpy as np
from PIL import Image
from scipy import ndimage
from rembg import new_session, remove

UP = '/mnt/user-data/uploads/'
BG = UP + '1000066536.jpg'
GROUP = UP + '1000066538.png'          # radio (com unidade de medidor) e caderno
BTN_A = UP + '1000066539.png'          # icone do botao A
os.makedirs('assets/sprites', exist_ok=True)

bg = Image.open(BG).convert('RGB').resize((960, 540), Image.LANCZOS)
with open('assets/cabine.ppm', 'wb') as f:
    f.write(b'P6\n960 540\n255\n')
    f.write(bg.tobytes())
print('cabine.ppm ok')

sess = new_session('u2net')

def cutout(im_rgb, width):
    im = remove(im_rgb, session=sess).convert('RGBA')
    a = np.array(im.split()[-1]) > 40
    lab, n = ndimage.label(a)
    if n:
        sizes = ndimage.sum(a, lab, range(1, n + 1))
        keep = np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 0.05 * sizes.max()])
        im.putalpha(Image.fromarray((np.array(im.split()[-1]) * keep).astype('uint8')))
    im = im.crop(im.getbbox())
    h = round(im.height * width / im.width)
    return im.resize((width, h), Image.LANCZOS)

PAD = 6          # margem transparente: a borda nunca e cortada pela caixa do item
BORDER = 3.2     # espessura da borda em pixels (antialias)

def pad(im, p=PAD):
    out = Image.new('RGBA', (im.width + 2 * p, im.height + 2 * p), (0, 0, 0, 0))
    out.paste(im, (p, p))
    return out

def outlined(im):
    """Borda branca suave: distancia euclidiana ate o objeto, com alfa antialias."""
    a = np.array(im.split()[-1]).astype(np.float32) / 255.0
    mask = a > 0.5
    dist = ndimage.distance_transform_edt(~mask)           # 0 dentro do objeto
    ring = np.clip(BORDER + 0.5 - dist, 0.0, 1.0) * (dist > 0)
    ring = ring * (1.0 - a)                                  # so fora do objeto
    border = np.zeros((im.height, im.width, 4), np.uint8)
    border[..., 0:3] = 255
    border[..., 3] = (ring * 255).astype(np.uint8)
    out = Image.fromarray(border, 'RGBA')
    out.alpha_composite(im)
    return out

def save_rgba(im, path):
    with open(path, 'wb') as f:
        f.write(struct.pack('<ii', im.width, im.height))
        f.write(np.array(im).astype('uint8').tobytes())

group = Image.open(GROUP).convert('RGB')
# recortes separados: radio (esquerda) e caderno (direita)
radio_src = group.crop((150, 130, 730, 655))
note_src = group.crop((705, 420, 1200, 630))
items = {
    'radio':    (radio_src, 180),
    'notebook': (note_src, 190),
}
for name, (src, w) in items.items():
    base = pad(cutout(src, w))
    sel = outlined(base)
    save_rgba(base, f'assets/sprites/{name}.rgba')
    save_rgba(sel, f'assets/sprites/{name}_sel.rgba')
    print(name, base.size)

# mapa e carta: mantem as imagens anteriores
for name, path, w in [('map', UP + '1000066533.png', 190), ('letter', UP + '1000066537.png', 120)]:
    base = pad(cutout(Image.open(path).convert('RGB'), w))
    sel = outlined(base)
    save_rgba(base, f'assets/sprites/{name}.rgba')
    save_rgba(sel, f'assets/sprites/{name}_sel.rgba')
    print(name, base.size)

# icone do botao A (ja tem transparencia): reduzido para 40x40
btn = Image.open(BTN_A).convert('RGBA').crop((130, 130, 894, 894)).resize((40, 40), Image.LANCZOS)
save_rgba(btn, 'assets/sprites/btn_a.rgba')
print('btn_a', btn.size)
