#ifndef VERIFICADOR_H
#define VERIFICADOR_H

#include <string>
#include <utility>
#include <vector>

#include "Grafo.h"

struct ResultadoVerificacao {
    bool valida = false;
    bool valorCorreto = false;
    int folhasRecalculadas = -1;
    std::string mensagem;

    bool aprovada() const { return valida && valorCorreto; }
};

ResultadoVerificacao verificarSolucao(const Grafo& g,
                                      const std::vector<std::pair<int, int>>& arestas,
                                      int valorReportado);

#endif
