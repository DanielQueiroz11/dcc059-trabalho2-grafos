#include "Grafo.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <queue>
#include <sstream>
#include <stdexcept>

Grafo::Grafo(int n) : n_(n), m_(0), adj_(n) {}

bool Grafo::adicionarAresta(int u, int v) {
    if (u == v) return false;
    if (u < 0 || v < 0 || u >= n_ || v >= n_)
        throw std::runtime_error("aresta com vertice fora do intervalo");

    adj_[u].push_back(v);
    adj_[v].push_back(u);
    ++m_;
    return true;
}

void Grafo::ordenarListas() {
    m_ = 0;
    for (std::vector<int>& lista : adj_) {
        std::sort(lista.begin(), lista.end());
        lista.erase(std::unique(lista.begin(), lista.end()), lista.end());
        m_ += static_cast<int>(lista.size());
    }
    m_ /= 2;
}

bool Grafo::existeAresta(int u, int v) const {
    if (u < 0 || v < 0 || u >= n_ || v >= n_) return false;
    const std::vector<int>& lista = adj_[u];
    return std::binary_search(lista.begin(), lista.end(), v);
}

bool Grafo::conexo() const {
    if (n_ == 0) return true;
    std::vector<char> visitado(n_, 0);
    std::queue<int> fila;
    fila.push(0);
    visitado[0] = 1;
    int alcancados = 1;
    while (!fila.empty()) {
        int u = fila.front();
        fila.pop();
        for (int w : adj_[u]) {
            if (!visitado[w]) {
                visitado[w] = 1;
                ++alcancados;
                fila.push(w);
            }
        }
    }
    return alcancados == n_;
}

double Grafo::densidade() const {
    if (n_ < 2) return 0.0;
    return static_cast<double>(m_) / (static_cast<double>(n_) * (n_ - 1) / 2.0);
}

static std::vector<long long> inteirosDaLinha(const std::string& linha) {
    std::vector<long long> nums;
    long long atual = 0;
    bool lendo = false;
    for (char c : linha) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            atual = atual * 10 + (c - '0');
            lendo = true;
        } else if (lendo) {
            nums.push_back(atual);
            atual = 0;
            lendo = false;
        }
    }
    if (lendo) nums.push_back(atual);
    return nums;
}

Grafo Grafo::lerArquivo(const std::string& caminho) {
    std::ifstream in(caminho);
    if (!in) throw std::runtime_error("nao foi possivel abrir " + caminho);

    long long n = -1, mDeclarado = -1, linhasAresta = 0;
    std::vector<std::pair<long long, long long>> arestas;
    std::string linha;

    while (std::getline(in, linha)) {
        size_t p = linha.find_first_not_of(" \t\r");
        if (p == std::string::npos) continue;
        std::string t = linha.substr(p);
        char c0 = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));

        if (n < 0 && c0 == 'V' && t.find(':') != std::string::npos) {
            std::vector<long long> nums = inteirosDaLinha(t);
            if (!nums.empty()) n = nums[0];
        } else if (mDeclarado < 0 && c0 == 'E' && t.find(':') != std::string::npos) {
            std::vector<long long> nums = inteirosDaLinha(t);
            if (!nums.empty()) mDeclarado = nums[0];
        } else if (c0 == 'E' && (t.size() > 1 && std::isdigit(static_cast<unsigned char>(t[1])))) {
            ++linhasAresta;
            std::vector<long long> nums = inteirosDaLinha(t);
            if (nums.size() >= 3) {
                arestas.emplace_back(nums[nums.size() - 2], nums.back());
            } else if (nums.size() == 2) {
                std::string id = std::to_string(linhasAresta);
                size_t fim = t.find_first_not_of("0123456789", 1);
                std::string colado = t.substr(1, fim - 1);
                if (colado.size() > id.size() && colado.compare(0, id.size(), id) == 0) {
                    arestas.emplace_back(std::stoll(colado.substr(id.size())), nums.back());
                }
            }
        } else if (std::isdigit(static_cast<unsigned char>(t[0]))) {
            std::vector<long long> nums = inteirosDaLinha(t);
            if (n < 0 && nums.size() >= 2) {
                n = nums[0];
                mDeclarado = nums[1];
            } else if (nums.size() >= 2) {
                arestas.emplace_back(nums[nums.size() - 2], nums.back());
            }
        }
    }

    if (n <= 0) throw std::runtime_error("numero de vertices nao encontrado em " + caminho);

    Grafo g(static_cast<int>(n));
    for (std::pair<long long, long long>& e : arestas) {
        g.adicionarAresta(static_cast<int>(e.first - 1), static_cast<int>(e.second - 1));
    }
    g.ordenarListas();

    if (mDeclarado >= 0 && mDeclarado != g.m_) {
        std::fprintf(stderr, "Aviso: arquivo declara E=%lld, lidas %d arestas distintas.\n",
                     mDeclarado, g.m_);
    }
    return g;
}
