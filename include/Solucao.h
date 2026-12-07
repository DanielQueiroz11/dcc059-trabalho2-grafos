#ifndef SOLUCAO_H
#define SOLUCAO_H

#include <string>
#include <utility>
#include <vector>

struct Solucao {
    std::vector<std::pair<int, int>> arestas;
    int folhas = 0;

    void salvar(const std::string& caminho, int n) const;
};

Solucao lerSolucao(const std::string& caminho);

#endif
