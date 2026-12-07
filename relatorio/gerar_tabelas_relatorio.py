import csv
import os
import sys
from collections import defaultdict

raiz = sys.argv[1]
saida = os.path.join(raiz, "relatorio", "tabelas")
os.makedirs(saida, exist_ok=True)

ALGS = ["guloso", "rand_0.05", "rand_0.15", "rand_0.30", "reativo"]

OPT = {
    "V0030_d10": 15, "V0030_d20": 23, "V0030_d30": 26, "V0030_d50": 27, "V0030_d70": 28,
    "V0050_d05": 19, "V0050_d10": 38, "V0050_d20": 43, "V0050_d30": 45, "V0050_d50": 47, "V0050_d70": 48,
    "V0070_d05": 43, "V0070_d10": 57, "V0070_d20": 63, "V0070_d30": 65, "V0070_d50": 67, "V0070_d70": 68,
    "V0100_d05": 76, "V0100_d10": 87, "V0100_d20": 92, "V0100_d30": 94, "V0100_d50": 96, "V0100_d70": 97,
    "V0120_d05": 95, "V0120_d10": 107, "V0120_d20": 112, "V0120_d30": 114, "V0120_d50": 116, "V0120_d70": 117,
    "V0150_d05": 124, "V0150_d10": 136, "V0150_d20": 141, "V0150_d30": 144, "V0150_d50": 146, "V0150_d70": 147,
    "V0200_d50": 196, "V0200_d70": 197,
}

ref = {}
with open(os.path.join(raiz, "referencias.csv"), encoding="utf-8") as f:
    for r in csv.DictReader(f):
        if r["max"].strip():
            ref[r["instancia"]] = int(r["max"])

dados = defaultdict(lambda: defaultdict(list))
info = {}
with open(os.path.join(raiz, "resultados", "resultados.csv"), encoding="utf-8") as f:
    for r in csv.DictReader(f):
        assert r["verificador"] == "aprovada"
        inst = r["instancia"].replace(".txt", "")
        alg = r["algoritmo"]
        if alg == "randomizado":
            alg = f"rand_{float(r['alpha']):.2f}"
        dados[inst][alg].append((int(r["folhas"]), float(r["tempo_s"])))
        info[inst] = (int(r["n"]), int(r["m"]))


def chave(nome):
    try:
        v, d = nome.split("_")
        return (int(v[1:]), int(d[1:]))
    except ValueError:
        return (10**9, 0)


insts = sorted(dados, key=chave)
for i in insts:
    for a in ALGS:
        assert len(dados[i][a]) == 10, (i, a)


def melhor(i, a):
    return max(z for z, _ in dados[i][a])


def media(i, a):
    return sum(z for z, _ in dados[i][a]) / 10


def tempo(i, a):
    return sum(t for _, t in dados[i][a]) / 10


def desvio(lit, z):
    return (lit - z) / lit * 100


def br(x, casas):
    s = f"{x:.{casas}f}".replace(".", ",")
    return "0," + "0" * casas if s == "-0," + "0" * casas else s


def nome_tex(i):
    return i.replace("_", "\\_")


def linhas_desvio(func):
    linhas, somas = [], defaultdict(float)
    com_ref = [i for i in insts if i in ref]
    for i in com_ref:
        vals = [desvio(ref[i], func(i, a)) for a in ALGS]
        mn = min(round(v, 2) for v in vals)
        cel = []
        for a, v in zip(ALGS, vals):
            somas[a] += v
            t = br(v, 2)
            cel.append(f"\\textbf{{{t}}}" if round(v, 2) == mn else t)
        linhas.append([nome_tex(i), str(ref[i])] + cel)
    medias = [somas[a] / len(com_ref) for a in ALGS]
    mn = min(round(v, 2) for v in medias)
    rodape = ["\\textbf{Média}", ""] + [
        f"\\textbf{{{br(v, 2)}}}" if round(v, 2) == mn else br(v, 2) for v in medias
    ]
    return linhas, rodape


def linhas_tempo():
    linhas, somas = [], defaultdict(float)
    for i in insts:
        cel = []
        for a in ALGS:
            t = tempo(i, a)
            somas[a] += t
            cel.append(br(t, 4) if t >= 0.00005 else "$<$0,0001")
        linhas.append([nome_tex(i)] + cel)
    rodape = ["\\textbf{Média}"] + [br(somas[a] / len(insts), 4) for a in ALGS]
    return linhas, rodape


CAB_ALG = "\\textbf{G} & \\textbf{0,05} & \\textbf{0,15} & \\textbf{0,30} & \\textbf{R}"


def tabela_dupla(linhas, rodape, ncols_extra, cab_extra, legenda, rotulo, nota):
    meio = (len(linhas) + 1) // 2
    esq, dir_ = linhas[:meio], linhas[meio:]
    ncol = ncols_extra + 6
    spec = "|" + "l|" + "r|" * (ncol - 1)
    out = []
    out.append("\\begin{table}[p]")
    out.append("\\centering")
    out.append(f"\\caption{{{legenda}}}")
    out.append(f"\\label{{{rotulo}}}")
    out.append("\\scriptsize")
    out.append("\\setlength{\\tabcolsep}{2.2pt}")
    out.append("\\renewcommand{\\arraystretch}{1.0}")
    out.append(f"\\begin{{tabular}}{{{spec}@{{\\hspace{{6pt}}}}{spec}}}")
    out.append("\\hline")
    cab = f"\\textbf{{Instância}} & {cab_extra}{CAB_ALG}"
    out.append(f"{cab} & {cab} \\\\ \\hline")
    for k in range(meio):
        a = " & ".join(esq[k])
        b = " & ".join(dir_[k]) if k < len(dir_) else " & ".join([""] * ncol)
        out.append(f"{a} & {b} \\\\")
    out.append("\\hline")
    vazio = " & ".join([""] * ncol)
    out.append(f"{vazio} & {' & '.join(rodape)} \\\\ \\hline")
    out.append("\\end{tabular}")
    out.append("")
    out.append(f"\\vspace{{2pt}}\\parbox{{0.95\\textwidth}}{{\\scriptsize {nota}}}")
    out.append("\\end{table}")
    return "\n".join(out) + "\n"


NOTA_ALG = ("G: guloso; 0,05, 0,15 e 0,30: guloso randomizado com o respectivo $\\alpha$; "
            "R: guloso randomizado reativo.")

linhas, rodape = linhas_desvio(melhor)
with open(os.path.join(saida, "desvio_melhor.tex"), "w", encoding="utf-8") as f:
    f.write(tabela_dupla(
        linhas, rodape, 1, "\\textbf{Lit.} & ",
        "Desvio percentual da melhor solução das 10 execuções em relação à "
        "melhor solução da literatura (coluna Max do MGA). Valores negativos indicam mais "
        "folhas que a literatura; em negrito, o menor desvio de cada instância",
        "tabDesvioMelhor",
        NOTA_ALG + " Lit.: número de folhas da coluna Max de \\cite{hosseinmardi2023}. "
        "A instância Arasbaran\\_Real\\_Case não tem valor de referência e foi omitida."))

linhas, rodape = linhas_desvio(media)
with open(os.path.join(saida, "desvio_media.tex"), "w", encoding="utf-8") as f:
    f.write(tabela_dupla(
        linhas, rodape, 1, "\\textbf{Lit.} & ",
        "Desvio percentual da média das melhores soluções das 10 execuções em relação "
        "à melhor solução da literatura; em negrito, o menor desvio de cada instância",
        "tabDesvioMedia",
        NOTA_ALG + " Lit.: número de folhas da coluna Max de \\cite{hosseinmardi2023}."))

linhas, rodape = linhas_tempo()
with open(os.path.join(saida, "tempos.tex"), "w", encoding="utf-8") as f:
    f.write(tabela_dupla(
        linhas, rodape, 0, "",
        "Tempo médio das 10 execuções de cada algoritmo (em segundos)",
        "tabTempos",
        NOTA_ALG + " O tempo do randomizado inclui as 30 construções e o do reativo, as 300."))

out = []
out.append("\\begin{table}[p]")
out.append("\\centering")
out.append("\\caption{Número de folhas obtido: melhor valor (Mel.) e média (Méd.) das 10 "
           "execuções de cada algoritmo, valor da literatura (Lit.) e ótimo provado (Opt.), "
           "quando conhecido}")
out.append("\\label{tabValores}")
out.append("\\tiny")
out.append("\\setlength{\\tabcolsep}{2.4pt}")
out.append("\\renewcommand{\\arraystretch}{0.92}")
out.append("\\begin{tabular}{|l|r|r|r|r|r|r|r|r|r|r|r|r|r|}")
out.append("\\hline")
out.append("& & & \\multicolumn{2}{c|}{\\textbf{Guloso}} & \\multicolumn{2}{c|}{\\textbf{Rand. 0,05}} & "
           "\\multicolumn{2}{c|}{\\textbf{Rand. 0,15}} & \\multicolumn{2}{c|}{\\textbf{Rand. 0,30}} & "
           "\\multicolumn{2}{c|}{\\textbf{Reativo}} & \\\\ \\cline{4-13}")
out.append("\\textbf{Instância} & \\textbf{$|V|$} & \\textbf{$|E|$} & Mel. & Méd. & Mel. & Méd. & "
           "Mel. & Méd. & Mel. & Méd. & Mel. & Méd. & \\textbf{Lit.} / \\textbf{Opt.} \\\\ \\hline")
for i in insts:
    n, m = info[i]
    cel = [nome_tex(i), str(n), f"{m:,}".replace(",", ".")]
    melhores = [melhor(i, a) for a in ALGS]
    mx = max(melhores)
    for a, b in zip(ALGS, melhores):
        cel.append(f"\\textbf{{{b}}}" if b == mx else str(b))
        cel.append(br(media(i, a), 1))
    lit = str(ref[i]) if i in ref else "--"
    opt = str(OPT[i]) if i in OPT else "--"
    cel.append(f"{lit} / {opt}")
    out.append(" & ".join(cel) + " \\\\")
out.append("\\hline")
out.append("\\end{tabular}")
out.append("\\end{table}")
with open(os.path.join(saida, "valores.tex"), "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

grupos = defaultdict(list)
for i in insts:
    if i in ref:
        grupos[info[i][0]].append(i)
out = []
out.append("\\begin{tabular}{|r|r|r|r|r|r|r|r|}")
out.append("\\hline")
out.append("\\textbf{$|V|$} & \\textbf{Inst.} & \\textbf{Guloso} & \\textbf{Rand. 0,05} & "
           "\\textbf{Rand. 0,15} & \\textbf{Rand. 0,30} & \\textbf{Reativo} & \\textbf{Tempo R (s)} \\\\ \\hline")
for n in sorted(grupos):
    g = grupos[n]
    vals = [sum(desvio(ref[i], melhor(i, a)) for i in g) / len(g) for a in ALGS]
    mn = min(round(v, 2) for v in vals)
    cel = [str(n), str(len(g))]
    cel += [f"\\textbf{{{br(v, 2)}}}" if round(v, 2) == mn else br(v, 2) for v in vals]
    cel.append(br(sum(tempo(i, "reativo") for i in g) / len(g), 4))
    out.append(" & ".join(cel) + " \\\\")
out.append("\\hline")
out.append("\\end{tabular}")
with open(os.path.join(saida, "resumo_grupos.tex"), "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

dens = defaultdict(list)
for i in insts:
    if i in ref:
        dens[i.split("_d")[1]].append(i)
out = []
out.append("\\begin{tabular}{|r|r|r|r|r|r|r|}")
out.append("\\hline")
out.append("\\textbf{Densidade} & \\textbf{Inst.} & \\textbf{Guloso} & \\textbf{Rand. 0,05} & "
           "\\textbf{Rand. 0,15} & \\textbf{Rand. 0,30} & \\textbf{Reativo} \\\\ \\hline")
for d in sorted(dens):
    g = dens[d]
    vals = [sum(desvio(ref[i], melhor(i, a)) for i in g) / len(g) for a in ALGS]
    mn = min(round(v, 2) for v in vals)
    cel = [f"0,{d}", str(len(g))]
    cel += [f"\\textbf{{{br(v, 2)}}}" if round(v, 2) == mn else br(v, 2) for v in vals]
    out.append(" & ".join(cel) + " \\\\")
out.append("\\hline")
out.append("\\end{tabular}")
with open(os.path.join(saida, "resumo_densidade.tex"), "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("=== estatisticas para o texto")
com_ref = [i for i in insts if i in ref]
for a in ALGS:
    neg = sum(1 for i in com_ref if melhor(i, a) > ref[i])
    eq = sum(1 for i in com_ref if melhor(i, a) == ref[i])
    pior = sum(1 for i in com_ref if melhor(i, a) < ref[i])
    best = sum(1 for i in insts if melhor(i, a) == max(melhor(i, b) for b in ALGS))
    print(f"{a}: melhor que Lit {neg}, igual {eq}, pior {pior}; melhor entre algs em {best}/{len(insts)}")
for a in ALGS:
    acima = [i for i in OPT if melhor(i, a) > OPT[i]]
    iguala = sum(1 for i in OPT if melhor(i, a) == OPT[i])
    print(f"{a}: iguala opt {iguala}/{len(OPT)}; acima do opt: {acima}")
mga_opt = sum(1 for i in OPT if ref[i] == OPT[i])
print(f"MGA Max iguala opt em {mga_opt}/{len(OPT)}")
nao = [i for i in insts if melhor(i, "reativo") < max(melhor(i, b) for b in ALGS)]
for i in nao:
    print("reativo perde em", i, {a: melhor(i, a) for a in ALGS})
print("arasbaran", {a: (melhor("Arasbaran_Real_Case", a), media("Arasbaran_Real_Case", a)) for a in ALGS})
for a in ALGS:
    print(a, "tempo max", max(tempo(i, a) for i in insts), max(insts, key=lambda i: tempo(i, a)))
