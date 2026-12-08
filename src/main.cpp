#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "Algoritmos.h"
#include "Grafo.h"
#include "Solucao.h"
#include "Verificador.h"

namespace {

struct Parametros {
    std::string algoritmo;
    std::string instancia;
    double alpha = 0.10;
    int iteracoes = -1;
    std::vector<double> alphas = {0.05, 0.10, 0.15, 0.20, 0.25, 0.30, 0.40, 0.50};
    int bloco = 30;
    double delta = 10.0;
    bool temSemente = false;
    unsigned long long semente = 0;
    std::string csv = "resultados.csv";
    std::string saida;
    bool passos = false;

    std::string arquivoSolucao;
    int valorReportado = -1;
};

void uso() {
    std::fprintf(stderr,
                 "Uso:\n"
                 "  ./mlst guloso      <instancia> [--passos] [opcoes]\n"
                 "  ./mlst randomizado <instancia> [--alpha A] [--iter N] [opcoes]\n"
                 "  ./mlst reativo     <instancia> [--alphas a1,a2,...] [--iter N] [--bloco B] "
                 "[--delta D] [opcoes]\n"
                 "  ./mlst verificar   <instancia> <arquivo_solucao> <valor_reportado>\n"
                 "Opcoes: --seed S  --csv arquivo.csv  --saida solucao.txt\n");
}

std::vector<double> lerListaAlphas(const std::string& s) {
    std::vector<double> v;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) v.push_back(std::stod(item));
    return v;
}

Parametros lerParametros(int argc, char** argv) {
    if (argc < 3) {
        uso();
        std::exit(1);
    }
    Parametros p;
    p.algoritmo = argv[1];
    p.instancia = argv[2];
    int i = 3;
    if (p.algoritmo == "verificar") {
        if (argc < 5) {
            uso();
            std::exit(1);
        }
        p.arquivoSolucao = argv[3];
        p.valorReportado = std::atoi(argv[4]);
        return p;
    }
    for (; i < argc; ++i) {
        std::string a = argv[i];
        std::function<std::string()> proximo = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Faltou o valor de %s\n", a.c_str());
                std::exit(1);
            }
            return argv[++i];
        };
        if (a == "--alpha")
            p.alpha = std::stod(proximo());
        else if (a == "--iter")
            p.iteracoes = std::stoi(proximo());
        else if (a == "--alphas")
            p.alphas = lerListaAlphas(proximo());
        else if (a == "--bloco")
            p.bloco = std::stoi(proximo());
        else if (a == "--delta")
            p.delta = std::stod(proximo());
        else if (a == "--seed") {
            p.semente = std::stoull(proximo());
            p.temSemente = true;
        } else if (a == "--csv")
            p.csv = proximo();
        else if (a == "--saida")
            p.saida = proximo();
        else if (a == "--passos")
            p.passos = true;
        else {
            std::fprintf(stderr, "Opcao desconhecida: %s\n", a.c_str());
            uso();
            std::exit(1);
        }
    }
    if (p.iteracoes < 0) p.iteracoes = (p.algoritmo == "reativo") ? 300 : 30;
    return p;
}

std::string dataHoraAgora() {
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    return buf;
}

std::string nomeBase(const std::string& caminho) {
    size_t p = caminho.find_last_of("/\\");
    return p == std::string::npos ? caminho : caminho.substr(p + 1);
}

std::string juntarAlphas(const std::vector<double>& a) {
    std::ostringstream ss;
    for (size_t i = 0; i < a.size(); ++i) ss << (i ? "|" : "") << a[i];
    return ss.str();
}

void registrarCSV(const Parametros& p, const Grafo& g, const ResultadoAlgoritmo& r, double segundos,
                  bool aprovada) {
    bool novo;
    {
        std::ifstream teste(p.csv);
        novo = !teste.good() || teste.peek() == std::ifstream::traits_type::eof();
    }
    std::ofstream out(p.csv, std::ios::app);
    if (!out) {
        std::fprintf(stderr, "Aviso: nao foi possivel escrever em %s\n", p.csv.c_str());
        return;
    }
    if (novo)
        out << "data_hora,instancia,n,m,densidade,algoritmo,alpha,alphas_reativo,iteracoes,"
               "bloco,semente,tempo_s,folhas,media_iteracoes,melhor_alpha,iteracao_melhor,"
               "verificador\n";

    const bool rand = p.algoritmo != "guloso";
    char dens[32], tempo[32], media[32];
    std::snprintf(dens, sizeof dens, "%.4f", g.densidade());
    std::snprintf(tempo, sizeof tempo, "%.6f", segundos);
    std::snprintf(media, sizeof media, "%.4f", r.mediaIteracoes);

    out << dataHoraAgora() << ',' << nomeBase(p.instancia) << ',' << g.numVertices() << ','
        << g.numArestas() << ',' << dens << ',' << p.algoritmo << ','
        << (p.algoritmo == "randomizado" ? std::to_string(p.alpha) : "") << ','
        << (p.algoritmo == "reativo" ? juntarAlphas(p.alphas) : "") << ','
        << (rand ? std::to_string(p.iteracoes) : "") << ','
        << (p.algoritmo == "reativo" ? std::to_string(p.bloco) : "") << ','
        << (rand ? std::to_string(p.semente) : "") << ',' << tempo << ',' << r.melhor.folhas << ','
        << (rand ? media : "") << ','
        << (p.algoritmo == "reativo" ? std::to_string(r.melhorAlpha) : "") << ','
        << (rand ? std::to_string(r.iteracaoMelhor) : "") << ','
        << (aprovada ? "aprovada" : "REPROVADA") << '\n';
}

int modoVerificar(const Parametros& p) {
    Grafo g = Grafo::lerArquivo(p.instancia);
    Solucao s = lerSolucao(p.arquivoSolucao);
    ResultadoVerificacao r = verificarSolucao(g, s.arestas, p.valorReportado);
    std::printf("Instancia: %s (n=%d, m=%d)\n", nomeBase(p.instancia).c_str(), g.numVertices(),
                g.numArestas());
    std::printf("Arvore geradora valida: %s\n", r.valida ? "sim" : "nao");
    if (r.valida) std::printf("Folhas recalculadas: %d\n", r.folhasRecalculadas);
    std::printf("Resultado: %s - %s\n", r.aprovada() ? "APROVADA" : "REPROVADA",
                r.mensagem.c_str());
    return r.aprovada() ? 0 : 2;
}

}

int main(int argc, char** argv) {
    Parametros p = lerParametros(argc, argv);

    try {
        if (p.algoritmo == "verificar") return modoVerificar(p);
        if (p.algoritmo != "guloso" && p.algoritmo != "randomizado" && p.algoritmo != "reativo") {
            uso();
            return 1;
        }

        Grafo g = Grafo::lerArquivo(p.instancia);
        if (!g.conexo()) {
            std::fprintf(stderr, "Erro: o grafo nao e conexo; nao ha arvore geradora.\n");
            return 1;
        }

        if (!p.temSemente)
            p.semente = static_cast<unsigned long long>(
                std::chrono::system_clock::now().time_since_epoch().count());
        std::mt19937 rng(static_cast<std::mt19937::result_type>(p.semente));

        std::printf("Instancia: %s (n=%d, m=%d, densidade=%.3f)\n", nomeBase(p.instancia).c_str(),
                    g.numVertices(), g.numArestas(), g.densidade());
        std::printf("Algoritmo: %s\n", p.algoritmo.c_str());
        if (p.algoritmo != "guloso") std::printf("Semente: %llu\n", p.semente);

        ResultadoAlgoritmo r;
        std::chrono::steady_clock::time_point inicio = std::chrono::steady_clock::now();
        if (p.algoritmo == "guloso") {
            r = gulosoDeterministico(g, p.passos);
        } else if (p.algoritmo == "randomizado") {
            std::printf("alpha=%.3f, iteracoes=%d\n", p.alpha, p.iteracoes);
            r = gulosoRandomizado(g, p.alpha, p.iteracoes, rng);
        } else {
            std::printf("alphas=%s, iteracoes=%d, bloco=%d, delta=%.1f\n",
                        juntarAlphas(p.alphas).c_str(), p.iteracoes, p.bloco, p.delta);
            r = gulosoReativo(g, p.alphas, p.iteracoes, p.bloco, rng, p.delta);
        }
        std::chrono::steady_clock::time_point fim = std::chrono::steady_clock::now();
        double segundos = std::chrono::duration<double>(fim - inicio).count();

        ResultadoVerificacao ver = verificarSolucao(g, r.melhor.arestas, r.melhor.folhas);

        std::printf("Folhas: %d\n", r.melhor.folhas);
        if (p.algoritmo != "guloso") {
            std::printf("Media das %d construcoes: %.3f\n", p.iteracoes, r.mediaIteracoes);
            std::printf("Melhor solucao na iteracao %d\n", r.iteracaoMelhor + 1);
        }
        if (p.algoritmo == "reativo") {
            std::printf("Alpha da melhor solucao: %.3f\nProbabilidades finais:", r.melhorAlpha);
            for (size_t i = 0; i < p.alphas.size(); ++i)
                std::printf(" %.2f:%.3f", p.alphas[i], r.probabilidadesFinais[i]);
            std::printf("\n");
        }
        std::printf("Tempo: %.6f s\n", segundos);
        std::printf("Verificador: %s (%s)\n", ver.aprovada() ? "APROVADA" : "REPROVADA",
                    ver.mensagem.c_str());

        if (!p.saida.empty()) {
            r.melhor.salvar(p.saida, g.numVertices());
            std::printf("Solucao gravada em %s (formato do csacademy graph editor)\n",
                        p.saida.c_str());
        }
        registrarCSV(p, g, r, segundos, ver.aprovada());
        return ver.aprovada() ? 0 : 2;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Erro: %s\n", e.what());
        return 1;
    }
}
