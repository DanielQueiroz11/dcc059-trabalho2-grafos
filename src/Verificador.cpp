#include "Verificador.h"

#include <algorithm>
#include <numeric>
#include <set>

namespace {

class ConjuntosDisjuntos {
public:
    explicit ConjuntosDisjuntos(int n) : pai_(n) { std::iota(pai_.begin(), pai_.end(), 0); }
    int achar(int x) {
        while (pai_[x] != x) {
            pai_[x] = pai_[pai_[x]];
            x = pai_[x];
        }
        return x;
    }
    bool unir(int a, int b) {
        a = achar(a);
        b = achar(b);
        if (a == b) return false;
        pai_[a] = b;
        return true;
    }

private:
    std::vector<int> pai_;
};

}

ResultadoVerificacao verificarSolucao(const Grafo& g,
                                      const std::vector<std::pair<int, int>>& arestas,
                                      int valorReportado) {
    ResultadoVerificacao r;
    const int n = g.numVertices();

    if (static_cast<int>(arestas.size()) != n - 1) {
        r.mensagem = "a solucao tem " + std::to_string(arestas.size()) +
                     " arestas; uma arvore geradora deve ter " + std::to_string(n - 1);
        return r;
    }

    std::set<std::pair<int, int>> vistas;
    ConjuntosDisjuntos cd(n);
    std::vector<int> grauNaArvore(n, 0);

    for (const std::pair<int, int>& e : arestas) {
        int u = e.first, v = e.second;

        if (u < 0 || v < 0 || u >= n || v >= n) {
            r.mensagem = "aresta com vertice inexistente";
            return r;
        }
        if (u == v) {
            r.mensagem = "aresta e um laco (" + std::to_string(u + 1) + ")";
            return r;
        }
        std::pair<int, int> chave = std::make_pair(std::min(u, v), std::max(u, v));
        if (!vistas.insert(chave).second) {
            r.mensagem =
                "aresta repetida {" + std::to_string(u + 1) + "," + std::to_string(v + 1) + "}";
            return r;
        }

        if (!g.existeAresta(u, v)) {
            r.mensagem = "aresta {" + std::to_string(u + 1) + "," + std::to_string(v + 1) +
                         "} nao existe no grafo";
            return r;
        }

        if (!cd.unir(u, v)) {
            r.mensagem = "aresta {" + std::to_string(u + 1) + "," + std::to_string(v + 1) +
                         "} fecha um ciclo";
            return r;
        }
        ++grauNaArvore[u];
        ++grauNaArvore[v];
    }

    for (int v = 1; v < n; ++v) {
        if (cd.achar(v) != cd.achar(0)) {
            r.mensagem = "a arvore nao alcanca o vertice " + std::to_string(v + 1);
            return r;
        }
    }
    r.valida = true;

    r.folhasRecalculadas =
        static_cast<int>(std::count(grauNaArvore.begin(), grauNaArvore.end(), 1));
    r.valorCorreto = (r.folhasRecalculadas == valorReportado);
    r.mensagem = r.valorCorreto
                     ? "OK"
                     : "valor reportado (" + std::to_string(valorReportado) +
                           ") difere do recalculado (" + std::to_string(r.folhasRecalculadas) + ")";
    return r;
}
