#!/usr/bin/env python3
"""Confere a estrutura dos diálogos em data/dialogos/*.json.

Regras: caso com id e local do mapa; 3 a 4 etapas; cada etapa com fala, pergunta,
2 a 3 opções (exatamente uma certa, marcada com 1), tempo inteiro >= 0 e opções distintas.
Uso: python3 tools/check_dialogos.py [arquivo.json ...]
"""
import glob, json, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOCAIS = {"Cabine", "Ponte Velha", "Rua das Flores", "Av. Central", "Rua Lima",
          "Hospital Municipal", "Mirante", "Rua Amora", "Praça Sul", "Mercado", "Escola",
          "Estação", "Cemitério Velho", "Posto de Gasolina", "Igreja", "Delegacia",
          "Quartel dos Bombeiros", "Rodoviária", "Asilo São José", "Lava-rápido", "Farmácia",
          "Torre de Antena", "Vila Operária", "Bairro Alto", "Hotel Serra", "Padaria",
          "Ginásio", "Sítio Boa Vista", "Canil", "Rio Jacaré"}

def check(path):
    erros = []
    casos = json.load(open(path, encoding='utf-8'))
    ids = [c.get('id') for c in casos]
    if len(set(ids)) != len(ids):
        erros.append('ids repetidos')
    for c in casos:
        cid = c.get('id')
        if c.get('local') not in LOCAIS:
            erros.append(f'caso {cid}: local desconhecido {c.get("local")!r}')
        etapas = c.get('etapas', [])
        if not 3 <= len(etapas) <= 4:
            erros.append(f'caso {cid}: {len(etapas)} etapas (esperado 3 a 4)')
        for k, et in enumerate(etapas, 1):
            tag = f'caso {cid} etapa {k}'
            if not et.get('fala') or not et.get('pergunta'):
                erros.append(f'{tag}: fala ou pergunta vazia')
            ops = et.get('opcoes', [])
            if not 2 <= len(ops) <= 3:
                erros.append(f'{tag}: {len(ops)} opções (esperado 2 a 3)')
            certas = sum(1 for _, g in ops if g == 1)
            if certas != 1:
                erros.append(f'{tag}: {certas} respostas certas (esperado 1)')
            if len({t for t, _ in ops}) != len(ops):
                erros.append(f'{tag}: opções repetidas')
            s = et.get('secs')
            if not isinstance(s, int) or s < 0:
                erros.append(f'{tag}: tempo inválido {s!r}')
    return erros, len(casos)

if __name__ == '__main__':
    arquivos = sys.argv[1:] or sorted(glob.glob(os.path.join(ROOT, 'data', 'dialogos', '*.json')))
    total_erros = 0
    for a in arquivos:
        erros, n = check(a)
        print(f'{os.path.basename(a)}: {n} casos, {len(erros)} erro(s)')
        for e in erros:
            print('  -', e)
        total_erros += len(erros)
    sys.exit(1 if total_erros else 0)
