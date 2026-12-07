#ifndef GRAFO_H
#define GRAFO_H

#include <string>
#include <utility>
#include <vector>

class Grafo {
public:
    explicit Grafo(int n = 0);

    static Grafo lerArquivo(const std::string& caminho);

    bool adicionarAresta(int u, int v);

    int numVertices() const { return n_; }
    int numArestas() const { return m_; }
    int grau(int v) const { return static_cast<int>(adj_[v].size()); }
    const std::vector<int>& vizinhos(int v) const { return adj_[v]; }

    bool existeAresta(int u, int v) const;

    bool conexo() const;

    double densidade() const;

private:
    void ordenarListas();

    int n_;
    int m_;
    std::vector<std::vector<int>> adj_;
};

#endif
