#include <cstdint>
#include <cstdio>
#include <vector>

#include "Grafo.h"
#include "Solucao.h"
#include "Verificador.h"

using Mascara = std::uint32_t;

static bool conexoNaMascara(Mascara s, const std::vector<Mascara>& adj) {
    if (!s) return false;
    Mascara visit = s & (~s + 1);
    Mascara fronteira = visit;
    while (fronteira) {
        Mascara nova = 0;
        for (Mascara f = fronteira; f; f &= f - 1) nova |= adj[__builtin_ctz(f)];
        nova &= s & ~visit;
        visit |= nova;
        fronteira = nova;
    }
    return visit == s;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "Uso: ./exato <instancia> [arquivo_saida]\n");
        return 1;
    }
    Grafo g = Grafo::lerArquivo(argv[1]);
    const int n = g.numVertices();
    if (n > 25) {
        std::fprintf(stderr, "Instancia grande demais para forca bruta (n=%d)\n", n);
        return 1;
    }
    if (n < 3 || !g.conexo()) {
        std::fprintf(stderr, "Requer grafo conexo com n >= 3\n");
        return 1;
    }

    std::vector<Mascara> adj(n), fechada(n);
    for (int v = 0; v < n; ++v) {
        for (int w : g.vizinhos(v)) adj[v] |= Mascara(1) << w;
        fechada[v] = adj[v] | (Mascara(1) << v);
    }
    const Mascara todos = (n == 32) ? ~Mascara(0) : ((Mascara(1) << n) - 1);

    Mascara melhor = 0;
    for (int k = 1; k <= n && !melhor; ++k) {
        Mascara s = (Mascara(1) << k) - 1;
        while (s <= todos && s) {
            Mascara dom = 0;
            for (Mascara t = s; t; t &= t - 1) dom |= fechada[__builtin_ctz(t)];
            if (dom == todos && conexoNaMascara(s, adj)) {
                melhor = s;
                break;
            }
            Mascara c = s & (~s + 1), r = s + c;
            if (r == 0 || r > todos) break;
            s = (((r ^ s) >> 2) / c) | r;
        }
    }

    Solucao sol;
    std::vector<char> dentro(n, 0);
    int raiz = __builtin_ctz(melhor);
    std::vector<int> fila = {raiz};
    dentro[raiz] = 1;
    for (size_t i = 0; i < fila.size(); ++i) {
        int u = fila[i];
        for (int w : g.vizinhos(u))
            if (!dentro[w] && (melhor >> w & 1)) {
                dentro[w] = 1;
                sol.arestas.emplace_back(u, w);
                fila.push_back(w);
            }
    }
    for (int v = 0; v < n; ++v)
        if (!dentro[v])
            for (int w : g.vizinhos(v))
                if (melhor >> w & 1) {
                    sol.arestas.emplace_back(w, v);
                    dentro[v] = 1;
                    break;
                }

    const int c = __builtin_popcount(melhor);
    sol.folhas = n - c;
    ResultadoVerificacao ver = verificarSolucao(g, sol.arestas, sol.folhas);

    std::printf("n=%d  menor conjunto dominante conexo: %d vertices {", n, c);
    for (int v = 0; v < n; ++v)
        if (melhor >> v & 1) std::printf(" %d", v + 1);
    std::printf(" }\nOtimo: %d folhas\nVerificador: %s (%s)\n", sol.folhas,
                ver.aprovada() ? "APROVADA" : "REPROVADA", ver.mensagem.c_str());
    if (argc >= 3) sol.salvar(argv[2], n);
    return ver.aprovada() ? 0 : 2;
}
