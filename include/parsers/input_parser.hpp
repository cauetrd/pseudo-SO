#ifndef PSEUDO_SO_INPUT_PARSER_HPP
#define PSEUDO_SO_INPUT_PARSER_HPP

#include "pseudo_so/arquivos.hpp"
#include "pseudo_so/gerenciador_recursos.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace so::parsers {

struct DadosProcessoEntrada {
    int pid;
    int instante_inicializacao;
    int prioridade;
    int tempo_cpu;
    int working_set;
    bool working_set_valido;
    RequisicaoRecursos recursos;
};

struct ResultadoLeituraProcessos {
    bool sucesso;
    std::string mensagem;
    std::vector<DadosProcessoEntrada> processos;
};

struct ResultadoLeituraStrings {
    bool sucesso;
    std::string mensagem;
    std::vector<std::vector<int>> referencias_por_pid;
};

ResultadoLeituraProcessos ler_arquivo_processos(const std::string& caminho);

ResultadoLeituraStrings ler_arquivo_strings(
    const std::string& caminho,
    std::size_t quantidade_processos);

ConfiguracaoDisco ler_arquivo_operacoes(const std::string& caminho);
ConfiguracaoDisco ler_arquivo_operacoes(std::istream& entrada);

} // namespace so::parsers

#endif
