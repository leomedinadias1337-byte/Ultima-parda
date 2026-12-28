#!/usr/bin/env python3
"""Converte script/*.vn em src/script_data.c e src/script_data.h.

Os capitulos viram literais de texto em C, assim o jogo nao depende de arquivos
em tempo de execucao (requisito para portar a consoles sem sistema de arquivos).
"""
import glob
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    files = sorted(glob.glob(os.path.join(ROOT, "script", "*.vn")))
    if not files:
        sys.exit("nenhum .vn em script/")
    out = ['/* GERADO por tools/gen_script.py a partir dos arquivos .vn da pasta script. Nao editar. */',
           '#include "script_data.h"', ""]
    nomes = []
    for i, f in enumerate(files):
        nome = os.path.splitext(os.path.basename(f))[0]
        nomes.append(nome)
        with open(f, encoding="utf-8") as fh:
            linhas = fh.read().replace("\r", "").split("\n")
        dados = ("\n".join(linhas)).encode("utf-8") + b"\x00"
        out.append("static const unsigned char FONTE_%d[] = {" % i)
        for k in range(0, len(dados), 16):
            out.append("    " + ", ".join("0x%02X" % b for b in dados[k:k + 16]) + ",")
        out.append("};")
        out.append("")
    out.append("const char *const CAPITULO_FONTE[] = { %s };"
               % ", ".join("(const char *)FONTE_%d" % i for i in range(len(files))))
    out.append("const char *const CAPITULO_NOME[] = { %s };"
               % ", ".join('"%s"' % n for n in nomes))
    out.append("const int CAPITULO_TOTAL = %d;" % len(files))
    with open(os.path.join(ROOT, "src", "script_data.c"), "w", encoding="utf-8") as fh:
        fh.write("\n".join(out) + "\n")
    hdr = """/* GERADO por tools/gen_script.py. */
#ifndef INTERVALO_SCRIPT_DATA_H
#define INTERVALO_SCRIPT_DATA_H
extern const char *const CAPITULO_FONTE[];
extern const char *const CAPITULO_NOME[];
extern const int CAPITULO_TOTAL;
#endif
"""
    with open(os.path.join(ROOT, "src", "script_data.h"), "w", encoding="utf-8") as fh:
        fh.write(hdr)
    print("ok", len(files), "capitulo(s):", ", ".join(nomes))


if __name__ == "__main__":
    main()
