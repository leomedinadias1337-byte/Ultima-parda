#!/usr/bin/env python3
"""Gera src/data_gen.h e src/data_gen.c a partir de data/data.js.

Uso: python3 tools/gen_data.py      (precisa de node no PATH)
Os arquivos gerados são commitados, então o build não depende de node.
"""
import json
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAX_STAGES = 3
MAX_OPTS = 4


def cstr(s):
    s = s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')
    s = s.replace('??', '?\\?')  # evita trigrafos
    if any(ord(ch) < 32 for ch in s):
        raise ValueError('caractere de controle em: %r' % s)
    return '"' + s + '"'


def load():
    out = subprocess.run(
        ['node', os.path.join(ROOT, 'tools', 'dump_data.js'),
         os.path.join(ROOT, 'data', 'data.js')],
        capture_output=True, text=True, check=True).stdout
    return json.loads(out)


def main():
    d = load()
    nodes, cases, letters, blocks = d['NODES'], d['CASES'], d['LETTERS'], d['BLOCKS']
    names = [n['n'] for n in nodes]

    def node_idx(name):
        return names.index(name)

    for c in cases:
        assert 1 <= len(c['stages']) <= MAX_STAGES, c['at']
        for st in c['stages']:
            assert 2 <= len(st['opts']) <= MAX_OPTS, (c['at'], st['q'])
            assert any(g == 1 for _, g in st['opts']), (c['at'], st['q'])

    h = []
    h.append('/* GERADO por tools/gen_data.py a partir de data/data.js. Não edite à mão. */')
    h.append('#ifndef DATA_GEN_H')
    h.append('#define DATA_GEN_H')
    h.append('')
    h.append('#define NNODES %d' % len(nodes))
    h.append('#define NCASES %d' % len(cases))
    h.append('#define NLETTERS %d' % len(letters))
    h.append('#define NBLOCKS %d' % len(blocks))
    h.append('#define MAX_STAGES %d' % MAX_STAGES)
    h.append('#define MAX_OPTS %d' % MAX_OPTS)
    h.append('')
    h.append('typedef struct { const char* name; int c; int r; int cabin; } Node;')
    h.append('typedef struct { const char* text; int good; } Opt;')
    h.append('typedef struct { const char* text; const char* q; int secs; int nopts;'
             ' Opt opts[MAX_OPTS]; } Stage;')
    h.append('typedef struct { int at; int when; const char* clue; int nstages;'
             ' Stage stages[MAX_STAGES]; } Case;')
    h.append('typedef struct { int when; const char* text; const char* clue; } Letter;')
    h.append('typedef struct { int node; int when; const char* text; } Block;')
    h.append('')
    h.append('extern const Node NODES[NNODES];')
    h.append('extern const Case CASES[NCASES];')
    h.append('extern const Letter LETTERS[NLETTERS];')
    h.append('extern const Block BLOCKS[NBLOCKS];')
    h.append('extern const char* const CARTILHA;')
    h.append('')
    h.append('#endif')

    c_lines = ['/* GERADO por tools/gen_data.py a partir de data/data.js. Não edite à mão. */',
               '#include "data_gen.h"', '', 'const Node NODES[NNODES] = {']
    for n in nodes:
        c_lines.append('  {%s, %d, %d, %d},' % (cstr(n['n']), n['c'], n['r'],
                                                1 if n.get('cabin') else 0))
    c_lines.append('};')
    c_lines.append('')
    c_lines.append('const Case CASES[NCASES] = {')
    for c in cases:
        stages = []
        for st in c['stages']:
            opts = ', '.join('{%s, %d}' % (cstr(t), g) for t, g in st['opts'])
            stages.append('{%s, %s, %d, %d, {%s}}' % (cstr(st['text']), cstr(st['q']),
                                                     st['secs'], len(st['opts']), opts))
        c_lines.append('  {%d, %d, %s, %d, {%s}},' % (node_idx(c['at']), c['when'],
                                                     cstr(c['clue']), len(c['stages']),
                                                     ', '.join(stages)))
    c_lines.append('};')
    c_lines.append('')
    c_lines.append('const Letter LETTERS[NLETTERS] = {')
    for l in letters:
        c_lines.append('  {%d, %s, %s},' % (l['when'], cstr(l['text']), cstr(l['clue'])))
    c_lines.append('};')
    c_lines.append('')
    c_lines.append('const Block BLOCKS[NBLOCKS] = {')
    for b in blocks:
        c_lines.append('  {%d, %d, %s},' % (node_idx(b['node']), b['when'], cstr(b['text'])))
    c_lines.append('};')
    c_lines.append('')
    c_lines.append('const char* const CARTILHA = %s;' % cstr(d['CARTILHA']))
    c_lines.append('')

    with open(os.path.join(ROOT, 'src', 'data_gen.h'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(h) + '\n')
    with open(os.path.join(ROOT, 'src', 'data_gen.c'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(c_lines))
    print('gerado: %d locais, %d casos, %d cartas, %d bloqueios'
          % (len(nodes), len(cases), len(letters), len(blocks)))


if __name__ == '__main__':
    main()
