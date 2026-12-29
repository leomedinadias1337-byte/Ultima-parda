#!/usr/bin/env python3
"""Converte um video em assets/cabine_video.bin (quadros RGB565 com delta + zlib).

Uso: python3 tools/video_to_bin.py VIDEO.mp4 [saida.bin]
Requer ffmpeg no PATH e numpy. O video e lido por pipe; nada grande vai para o disco.
Formato (little-endian):
  cabecalho: "CVD1", u32 largura, u32 altura, u32 quadros, u32 quadro_chave, u32 fps
  indice: quadros x (u32 deslocamento, u32 tamanho) no arquivo
  dados: quadro chave (valor RGB565 cru) ou delta (diferenca mod 65536) para o anterior, zlib
"""
import subprocess, sys, zlib, struct
import numpy as np

W, H, FPS, KEY = 960, 540, 24, 24

def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    video = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "assets/cabine_video.bin"
    cmd = ["ffmpeg", "-v", "error", "-i", video, "-vf", f"scale={W}:{H}",
           "-r", str(FPS), "-pix_fmt", "rgb24", "-f", "rawvideo", "-"]
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    fsize = W * H * 3
    frames_blob, index, prev, n = [], [], None, 0
    while True:
        buf = proc.stdout.read(fsize)
        if len(buf) < fsize:
            break
        f = np.frombuffer(buf, dtype=np.uint8).reshape(H, W, 3)
        r = (f[..., 0] >> 3).astype(np.uint16)
        g = (f[..., 1] >> 2).astype(np.uint16)
        b = (f[..., 2] >> 3).astype(np.uint16)
        cur = (r << 11) | (g << 5) | b
        if n % KEY == 0 or prev is None:
            data = cur.astype("<u2").tobytes()
        else:
            data = ((cur.astype(np.int32) - prev.astype(np.int32)) & 0xFFFF).astype("<u2").tobytes()
        c = zlib.compress(data, 6)
        index.append((0, len(c)))
        frames_blob.append(c)
        prev = cur
        n += 1
    proc.wait()
    if n == 0:
        sys.exit("nenhum quadro lido")
    header_size = 4 + 5 * 4
    index_size = n * 8
    offset = header_size + index_size
    table = []
    for c in frames_blob:
        table.append((offset, len(c)))
        offset += len(c)
    with open(out, "wb") as fh:
        fh.write(b"CVD1" + struct.pack("<5I", W, H, n, KEY, FPS))
        for off, size in table:
            fh.write(struct.pack("<II", off, size))
        for c in frames_blob:
            fh.write(c)
    print("ok", out, n, "quadros,", round(offset / 1e6, 1), "MB")

if __name__ == "__main__":
    main()
