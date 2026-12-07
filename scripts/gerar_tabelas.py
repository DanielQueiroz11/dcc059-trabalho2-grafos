#!/usr/bin/env python3
import csv
import os
import sys
from collections import defaultdict

def chave_algoritmo(linha):
    alg = linha["algoritmo"]
    if alg == "randomizado":
        return f"rand_{float(linha['alpha']):.2f}"
    return alg

def ordem_algoritmos(chaves):
    rand = sorted(k for k in chaves if k.startswith("rand_"))
    return [k for k in ["guloso"] if k in chaves] + rand + [k for k in ["reativo"] if k in chaves]

def rotulo(k):
    if k == "guloso":
        return "Guloso"
    if k == "reativo":
        return "Reativo"
    return "Rand. $\\alpha=" + k.split("_")[1] + "$"

def chave_instancia(nome):

    try:
        v, d = nome.split("_")
        return (int(v[1:]), int(d[1:]))
    except ValueError:
        return (10**9, nome)

def main():
    if len(sys.argv) < 3:
        print("Uso: python3 scripts/gerar_tabelas.py resultados/resultados.csv referencias.csv [pasta_saida]")
        sys.exit(1)
    arq_res, arq_ref = sys.argv[1], sys.argv[2]
    saida = sys.argv[3] if len(sys.argv) > 3 else "resultados/tabelas"
    os.makedirs(saida, exist_ok=True)

    ref = {}
    with open(arq_ref, encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["max"].strip():
                ref[r["instancia"].replace(".txt", "")] = int(r["max"])

    dados = defaultdict(lambda: defaultdict(list))
    reprovadas = 0
    with open(arq_res, encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["verificador"] != "aprovada":
                reprovadas += 1
                continue
            inst = r["instancia"].replace(".txt", "")
            dados[inst][chave_algoritmo(r)].append((int(r["folhas"]), float(r["tempo_s"])))
    if reprovadas:
        print(f"ATENCAO: {reprovadas} linhas reprovadas pelo verificador foram descartadas")

    insts = sorted(dados, key=chave_instancia)
    algs = ordem_algoritmos({a for i in dados.values() for a in i})

    linhas_val, linhas_dm, linhas_dmed, linhas_t = [], [], [], []
    soma_dm = defaultdict(float)
    soma_dmed = defaultdict(float)
    soma_t = defaultdict(float)
    cont = defaultdict(int)
    avisos = []

    for inst in insts:
        lit = ref.get(inst)
        val, dm, dmed, tt = [inst], [inst], [inst], [inst]
        for a in algs:
            execs = dados[inst].get(a, [])
            if not execs:
                val += ["", ""]
                dm.append("")
                dmed.append("")
                tt.append("")
                continue
            melhor = max(z for z, _ in execs)
            media = sum(z for z, _ in execs) / len(execs)
            tempo = sum(t for _, t in execs) / len(execs)
            val += [melhor, f"{media:.1f}"]
            tt.append(f"{tempo:.4f}")
            soma_t[a] += tempo
            if lit:
                d1 = (lit - melhor) / lit * 100
                d2 = (lit - media) / lit * 100
                dm.append(f"{d1:.2f}")
                dmed.append(f"{d2:.2f}")
                soma_dm[a] += d1
                soma_dmed[a] += d2
                if d1 < 0:
                    avisos.append(f"{inst}/{a}: desvio negativo ({melhor} > Max {lit})")
            else:
                dm.append("")
                dmed.append("")
            cont[a] += 1
        val.append(lit if lit is not None else "")
        linhas_val.append(val)
        linhas_dm.append(dm)
        linhas_dmed.append(dmed)
        linhas_t.append(tt)

    def media_coluna(soma):
        return ["Média"] + [f"{soma[a] / cont[a]:.2f}" if cont[a] else "" for a in algs]

    linhas_dm.append(media_coluna(soma_dm))
    linhas_dmed.append(media_coluna(soma_dmed))
    linhas_t.append(["Média"] + [f"{soma_t[a] / cont[a]:.4f}" if cont[a] else "" for a in algs])

    cab_val = ["instancia"] + [f"{a}_{s}" for a in algs for s in ("melhor", "media")] + ["literatura"]
    cab_alg = ["instancia"] + algs

    def grava(nome, cab, linhas):
        with open(os.path.join(saida, nome + ".csv"), "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(cab)
            w.writerows(linhas)
        with open(os.path.join(saida, nome + ".tex"), "w", encoding="utf-8") as f:
            f.write("% " + " & ".join(rotulo(c) if c in algs else c for c in cab) + "\n")
            for l in linhas:
                cel = [str(c).replace("_", "\\_") for c in l]
                if l[0] == "Média":
                    f.write("\\midrule\n")
                    cel[0] = "\\textbf{Média}"
                f.write(" & ".join(cel) + " \\\\\n")

    grava("valores", cab_val, linhas_val)
    grava("desvio_melhor", cab_alg, linhas_dm)
    grava("desvio_media", cab_alg, linhas_dmed)
    grava("tempos", cab_alg, linhas_t)

    sem_ref = [i for i in insts if i not in ref]
    if sem_ref:
        print("Instancias sem valor de referencia:", ", ".join(sem_ref))
    for a in avisos:
        print("AVISO:", a)
    print(f"{len(insts)} instancias, algoritmos: {', '.join(algs)}. Tabelas em {saida}/")

if __name__ == "__main__":
    main()
