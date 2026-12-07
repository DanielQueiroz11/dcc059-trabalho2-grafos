#ifndef ALGORITMOS_H
#define ALGORITMOS_H

#include <random>
#include <vector>

#include "Grafo.h"
#include "Solucao.h"

struct ResultadoAlgoritmo {
    Solucao melhor;
    double mediaIteracoes = 0.0;
    double melhorAlpha = -1.0;
    int iteracaoMelhor = -1;
    std::vector<double> probabilidadesFinais;
};

ResultadoAlgoritmo gulosoDeterministico(const Grafo& g, bool passoAPasso = false);

Solucao construirRandomizado(const Grafo& g, double alpha, std::mt19937& rng);

ResultadoAlgoritmo gulosoRandomizado(const Grafo& g, double alpha, int iteracoes,
                                     std::mt19937& rng);

ResultadoAlgoritmo gulosoReativo(const Grafo& g, const std::vector<double>& alphas, int iteracoes,
                                 int tamanhoBloco, std::mt19937& rng, double delta = 10.0);

#endif
