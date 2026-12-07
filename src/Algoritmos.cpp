#include "Algoritmos.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace {

class Construcao {
public:
    explicit Construcao(const Grafo& g)
        : g_(g),
          n_(g.numVertices()),
          naArvore_(n_, 0),
          expandido_(n_, 0),
          ganho_(n_),
          grauArvore_(n_, 0),
          cobertos_(0) {
        for (int v = 0; v < n_; ++v) ganho_[v] = g.grau(v);
        sol_.arestas.reserve(n_ > 0 ? n_ - 1 : 0);
    }

    bool completa() const { return cobertos_ == n_; }
    int ganho(int v) const { return ganho_[v]; }

    void iniciar(int raiz) { entrarNaArvore(raiz); }

    void expandir(int v, std::vector<int>* novos = nullptr) {
        expandido_[v] = 1;
        if (novos) novos->clear();
        for (int w : g_.vizinhos(v)) {
            if (!naArvore_[w]) {
                entrarNaArvore(w);
                sol_.arestas.emplace_back(v, w);
                ++grauArvore_[v];
                ++grauArvore_[w];
                if (novos) novos->push_back(w);
            }
        }
    }

    void candidatos(std::vector<int>& saida) const {
        saida.clear();
        for (int v = 0; v < n_; ++v)
            if (naArvore_[v] && !expandido_[v] && ganho_[v] > 0) saida.push_back(v);
    }

    Solucao finalizar() {
        sol_.folhas = static_cast<int>(std::count(grauArvore_.begin(), grauArvore_.end(), 1));
        return sol_;
    }

private:
    void entrarNaArvore(int w) {
        naArvore_[w] = 1;
        ++cobertos_;
        for (int x : g_.vizinhos(w)) --ganho_[x];
    }

    const Grafo& g_;
    int n_;
    std::vector<char> naArvore_;
    std::vector<char> expandido_;
    std::vector<int> ganho_;
    std::vector<int> grauArvore_;
    int cobertos_;
    Solucao sol_;
};

int escolherNaLRC(const std::vector<int>& cand, const std::vector<int>& chave, double alpha,
                  std::mt19937& rng) {
    int kmax = std::numeric_limits<int>::min();
    int kmin = std::numeric_limits<int>::max();
    for (size_t i = 0; i < cand.size(); ++i) {
        kmax = std::max(kmax, chave[i]);
        kmin = std::min(kmin, chave[i]);
    }
    const double limiar = kmax - alpha * (kmax - kmin);
    std::vector<int> lrc;
    for (size_t i = 0; i < cand.size(); ++i)
        if (chave[i] >= limiar - 1e-9) lrc.push_back(cand[i]);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(lrc.size()) - 1);
    return lrc[dist(rng)];
}

bool melhorQue(const Grafo& g, int ganhoA, int a, int ganhoB, int b) {
    if (ganhoA != ganhoB) return ganhoA > ganhoB;
    if (g.grau(a) != g.grau(b)) return g.grau(a) > g.grau(b);
    return a < b;
}

}

ResultadoAlgoritmo gulosoDeterministico(const Grafo& g, bool passoAPasso) {
    ResultadoAlgoritmo res;
    const int n = g.numVertices();
    Construcao c(g);

    int raiz = 0;
    for (int v = 1; v < n; ++v)
        if (g.grau(v) > g.grau(raiz)) raiz = v;
    c.iniciar(raiz);
    if (passoAPasso) std::printf("Raiz escolhida: %d (grau %d)\n", raiz + 1, g.grau(raiz));

    std::vector<int> cand, novos;
    int passo = 0;
    int v = raiz;
    while (true) {
        if (passoAPasso)
            std::printf("Passo %d: expande %d (ganho %d); entram na arvore:", ++passo, v + 1,
                        c.ganho(v));
        c.expandir(v, &novos);
        if (passoAPasso) {
            for (int w : novos) std::printf(" %d", w + 1);
            std::printf("\n");
        }
        if (c.completa()) break;

        c.candidatos(cand);
        if (passoAPasso) {
            std::printf("   candidatos (vertice:ganho):");
            for (int u : cand) std::printf(" %d:%d", u + 1, c.ganho(u));
            std::printf("\n");
        }
        v = cand[0];
        for (size_t i = 1; i < cand.size(); ++i)
            if (melhorQue(g, c.ganho(cand[i]), cand[i], c.ganho(v), v)) v = cand[i];
    }

    res.melhor = c.finalizar();
    res.mediaIteracoes = res.melhor.folhas;
    res.iteracaoMelhor = 0;
    if (passoAPasso) std::printf("Arvore completa: %d folhas.\n", res.melhor.folhas);
    return res;
}

Solucao construirRandomizado(const Grafo& g, double alpha, std::mt19937& rng) {
    const int n = g.numVertices();
    Construcao c(g);

    std::vector<int> cand(n), chave(n);
    for (int v = 0; v < n; ++v) {
        cand[v] = v;
        chave[v] = g.grau(v);
    }
    int v = escolherNaLRC(cand, chave, alpha, rng);
    c.iniciar(v);

    while (true) {
        c.expandir(v);
        if (c.completa()) break;
        c.candidatos(cand);
        chave.resize(cand.size());
        for (size_t i = 0; i < cand.size(); ++i) chave[i] = c.ganho(cand[i]);
        v = escolherNaLRC(cand, chave, alpha, rng);
    }
    return c.finalizar();
}

ResultadoAlgoritmo gulosoRandomizado(const Grafo& g, double alpha, int iteracoes,
                                     std::mt19937& rng) {
    ResultadoAlgoritmo res;
    res.melhor.folhas = -1;
    double soma = 0.0;
    for (int it = 0; it < iteracoes; ++it) {
        Solucao s = construirRandomizado(g, alpha, rng);
        soma += s.folhas;
        if (s.folhas > res.melhor.folhas) {
            res.melhor = std::move(s);
            res.iteracaoMelhor = it;
        }
    }
    res.mediaIteracoes = iteracoes > 0 ? soma / iteracoes : 0.0;
    res.melhorAlpha = alpha;
    return res;
}

ResultadoAlgoritmo gulosoReativo(const Grafo& g, const std::vector<double>& alphas, int iteracoes,
                                 int tamanhoBloco, std::mt19937& rng, double delta) {
    ResultadoAlgoritmo res;
    res.melhor.folhas = -1;
    const int k = static_cast<int>(alphas.size());

    std::vector<double> prob(k, 1.0 / k);
    std::vector<double> soma(k, 0.0);
    std::vector<int> usos(k, 0);
    double somaTotal = 0.0;

    for (int it = 0; it < iteracoes; ++it) {
        if (it > 0 && it % tamanhoBloco == 0) {
            std::vector<double> q(k, 0.0);
            double somaQ = 0.0, somaQusados = 0.0;
            int usados = 0;
            for (int i = 0; i < k; ++i) {
                if (usos[i] > 0) {
                    double media = soma[i] / usos[i];

                    q[i] = std::pow(media / res.melhor.folhas, delta);
                    somaQusados += q[i];
                    ++usados;
                }
            }

            for (int i = 0; i < k; ++i)
                if (usos[i] == 0) q[i] = usados > 0 ? somaQusados / usados : 1.0;
            for (double x : q) somaQ += x;
            for (int i = 0; i < k; ++i) prob[i] = q[i] / somaQ;
        }

        std::discrete_distribution<int> sorteio(prob.begin(), prob.end());
        const int i = sorteio(rng);
        Solucao s = construirRandomizado(g, alphas[i], rng);

        soma[i] += s.folhas;
        ++usos[i];
        somaTotal += s.folhas;
        if (s.folhas > res.melhor.folhas) {
            res.melhor = std::move(s);
            res.melhorAlpha = alphas[i];
            res.iteracaoMelhor = it;
        }
    }
    res.mediaIteracoes = iteracoes > 0 ? somaTotal / iteracoes : 0.0;
    res.probabilidadesFinais = prob;
    return res;
}
