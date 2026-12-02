#ifndef PROCESSES_PARSER_HPP
#define PROCESSES_PARSER_HPP


#include <string>
#include <vector>

namespace so {
    struct PreProcesso{
        int tempo_inicializacao;
        int prioridade;
        int tempo_processador;
        int tamanho_max_conjunto_trabalho;
        int requisicao_impressora;
        int requisicao_scanner;
        int requisicao_modem;
        int requisicao_disco_sata;

    };
    namespace parsers {
        std::vector<PreProcesso*> Processos(const std::string& path = "input_files/processes.txt");
    }
}

#endif // PROCESSES_PARSER_HPP