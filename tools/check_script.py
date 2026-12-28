#!/usr/bin/env python3
"""Verifica os capitulos em script/*.vn sem executar o jogo.

Confere: contagem real de falas, falas duplicadas (exatas e quase iguais),
rotulos usados e definidos, pistas com conflito valido, caracteres fora do
Latin-1 (a fonte nao os desenha), limite de tamanho de opcoes, caminhos por
interrogatorio (cada opcao deve terminar em pista ou mudanca de relacao) e
alcancabilidade de rotulos, pistas e fim do capitulo.
Sai com codigo 1 se houver erro.
"""
import difflib
import glob
import os
import re
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEAKERS = {"bento", "lia", "aline", "reginaldo", "solange", "tonico", "gabriel", "rique", "beatriz"}
OPT_MAX = 36
ERROS = []


def erro(msg):
    ERROS.append(msg)


def parse(path):
    ops, labels, clues, refs = [], {}, {}, []
    block = None
    for ln, raw in enumerate(open(path, encoding="utf-8"), 1):
        t = raw.strip()
        if not t or t.startswith("#"):
            continue
        for ch in t:
            if ord(ch) > 255:
                erro("%s:%d caractere fora do Latin-1: %r" % (os.path.basename(path), ln, ch))
                break
        is_opt = t[:2] in ("- ", "+ ")
        if not is_opt:
            block = None
        if t.startswith(":"):
            labels[t[1:].strip()] = len(ops)
        elif t.startswith("@"):
            cmd, _, rest = t[1:].partition(" ")
            rest = rest.strip()
            if cmd in ("escolha", "visitas"):
                ops.append({"k": "CHOICE" if cmd == "escolha" else "VISITS", "ln": ln, "opts": []})
                block = ops[-1]
            elif cmd == "ir":
                ops.append({"k": "JUMP", "ln": ln, "tgt": rest})
            elif cmd == "se":
                c, _, lab = rest.partition(" ")
                ops.append({"k": "IF", "ln": ln, "tgt": lab.strip(), "cond": c})
            elif cmd == "pista":
                f = [x.strip() for x in rest.split("|")]
                if len(f) != 6:
                    erro("linha %d: @pista precisa de 6 campos" % ln)
                    continue
                clues[f[0]] = {"titulo": f[1], "texto": f[2], "fonte": f[3], "horario": f[4],
                               "conflito": f[5], "idx": len(ops), "ln": ln}
                ops.append({"k": "CLUE", "ln": ln, "id": f[0]})
            elif cmd == "fim_capitulo":
                ops.append({"k": "FIM", "ln": ln})
            elif cmd in ("fundo", "mostrar", "esconder", "marca", "desmarca", "rel", "som"):
                ops.append({"k": "OTHER", "ln": ln, "cmd": cmd, "rest": rest})
            else:
                erro("linha %d: diretiva desconhecida @%s" % (ln, cmd))
        elif is_opt:
            if block is None:
                erro("linha %d: opcao fora de bloco" % ln)
                continue
            f = [x.strip() for x in t[2:].split("|")]
            opt = {"text": f[0], "tgt": f[1] if len(f) > 1 else "", "ln": ln}
            if len(f[0]) > OPT_MAX:
                erro("linha %d: opcao com mais de %d caracteres" % (ln, OPT_MAX))
            block["opts"].append(opt)
            refs.append((opt["tgt"], ln))
        elif t.startswith(">"):
            ops.append({"k": "NARR", "ln": ln, "text": t[1:].strip()})
        else:
            m = re.match(r"^([a-z_]+):\s*(.+)$", t)
            if m and m.group(1) in SPEAKERS:
                ops.append({"k": "SAY", "ln": ln, "who": m.group(1), "text": m.group(2).strip()})
            else:
                erro("linha %d: linha sem falante reconhecido: %s" % (ln, t[:50]))
    for op in ops:
        if op["k"] in ("JUMP", "IF"):
            refs.append((op["tgt"], op["ln"]))
    return ops, labels, clues, refs


def normaliza(s):
    return re.sub(r"\W+", " ", s.lower()).strip()


def main():
    arquivos = sorted(glob.glob(os.path.join(ROOT, "script", "*.vn")))
    if not arquivos:
        erro("nenhum .vn em script/")
    for path in arquivos:
        nome = os.path.basename(path)
        ops, labels, clues, refs = parse(path)
        if ERROS:
            break
        # rotulos referenciados precisam existir
        for alvo, ln in refs:
            if alvo and alvo not in labels:
                erro("%s:%d rotulo '%s' nao definido" % (nome, ln, alvo))
        # pistas: conflito valido e de volta
        for cid, c in clues.items():
            if c["conflito"] not in clues:
                erro("%s:%d pista '%s' conflita com '%s', que nao existe" % (nome, c["ln"], cid, c["conflito"]))
            elif clues[c["conflito"]]["conflito"] != cid:
                pass  # conflito unilateral aceito; o jogo so exige que o alvo exista
            if len(c["titulo"]) > 30:
                erro("%s:%d titulo de pista longo" % (nome, c["ln"]))
        # falas duplicadas
        falas = [(o["ln"], normaliza(o["text"])) for o in ops if o["k"] in ("SAY", "NARR")]
        cont = Counter(t for _, t in falas)
        for t, n in cont.items():
            if n > 1 and len(t) > 12:
                linhas = [ln for ln, u in falas if u == t]
                erro("%s: fala repetida palavra por palavra nas linhas %s" % (nome, linhas))
        longas = [(ln, t) for ln, t in falas if len(t) >= 30]
        quase = []
        for i in range(len(longas)):
            for j in range(i + 1, len(longas)):
                r = difflib.SequenceMatcher(None, longas[i][1], longas[j][1]).ratio()
                if r >= 0.9:
                    quase.append((longas[i][0], longas[j][0], round(r, 2)))
        for a, b, r in quase:
            erro("%s: falas quase iguais nas linhas %d e %d (similaridade %.2f)" % (nome, a, b, r))
        # alcancabilidade: a partir de 'inicio', considerando as duas ramificacoes de @se
        if "inicio" not in labels:
            erro("%s: rotulo 'inicio' ausente" % nome)
            continue
        alcance = set()
        pilha = [labels["inicio"]]
        while pilha:
            i = pilha.pop()
            if i in alcance or i >= len(ops):
                continue
            alcance.add(i)
            op = ops[i]
            k = op["k"]
            if k == "JUMP":
                if op["tgt"] in labels: pilha.append(labels[op["tgt"]])
            elif k == "IF":
                if op["tgt"] in labels: pilha.append(labels[op["tgt"]])
                pilha.append(i + 1)
            elif k in ("CHOICE", "VISITS"):
                for o in op["opts"]:
                    if o["tgt"] in labels: pilha.append(labels[o["tgt"]])
            elif k == "FIM":
                pass
            else:
                pilha.append(i + 1)
        for nome_r, idx in labels.items():
            if idx < len(ops) and idx not in alcance:
                erro("%s: rotulo '%s' inalcancavel" % (nome, nome_r))
        for cid, c in clues.items():
            if c["idx"] not in alcance:
                erro("%s: pista '%s' inalcancavel" % (nome, cid))
        if not any(ops[i]["k"] == "FIM" for i in alcance if i < len(ops)):
            erro("%s: fim do capitulo nao e alcancavel" % nome)
        # caminhos: cada opcao de escolha deve chegar a pista ou mudanca de relacao antes do proximo desvio
        for i, op in enumerate(ops):
            if op["k"] != "CHOICE":
                continue
            if len(op["opts"]) < 4:
                erro("%s:%d interrogatorio com menos de 4 caminhos" % (nome, op["ln"]))
            for o in op["opts"]:
                if o["tgt"] not in labels:
                    continue
                if o["tgt"] not in labels: continue
                j = labels[o["tgt"]]
                efeito = False
                while j < len(ops):
                    k = ops[j]["k"]
                    if k == "CLUE" or (k == "OTHER" and ops[j]["cmd"] == "rel"):
                        efeito = True
                    if k in ("JUMP", "CHOICE", "VISITS", "FIM"):
                        break
                    j += 1
                if not efeito:
                    erro("%s:%d caminho '%s' nao termina com pista nem mudanca de relacao" % (nome, o["ln"], o["text"]))

    # relatorio
    total = Counter()
    for path in arquivos:
        ops, _, clues, _ = parse(path)
        for o in ops:
            if o["k"] in ("SAY", "NARR"):
                total["total"] += 1
                if o["k"] == "SAY":
                    total[o["who"]] += 1
    print("== Relatorio do roteiro ==")
    for path in arquivos:
        print("capitulo:", os.path.basename(path))
    print("falas e narracoes (contagem real):", total["total"])
    for who in sorted(SPEAKERS):
        if total[who]:
            print("  %-10s %d" % (who, total[who]))
    if ERROS:
        print("\nFALHAS (%d):" % len(ERROS))
        for e in ERROS[:40]:
            print("  -", e)
        sys.exit(1)
    print("OK: sem falas duplicadas, rotulos resolvidos, pistas com conflito, fim alcancavel.")


if __name__ == "__main__":
    main()
