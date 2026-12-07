#include "Solucao.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

void Solucao::salvar(const std::string& caminho, int n) const {
    std::ofstream out(caminho);
    if (!out) throw std::runtime_error("nao foi possivel gravar " + caminho);

    for (int v = 1; v <= n; ++v) out << v << '\n';
    for (const std::pair<int, int>& e : arestas) out << e.first + 1 << ' ' << e.second + 1 << '\n';
}

Solucao lerSolucao(const std::string& caminho) {
    std::ifstream in(caminho);
    if (!in) throw std::runtime_error("nao foi possivel abrir " + caminho);
    Solucao s;
    std::string linha;
    while (std::getline(in, linha)) {
        std::istringstream ss(linha);
        int u, v;
        if (ss >> u >> v) s.arestas.emplace_back(u - 1, v - 1);
    }
    return s;
}
