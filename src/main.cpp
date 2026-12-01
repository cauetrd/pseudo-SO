#include "parsers/processes_parser.hpp"
#include <iostream>

int main(int argc, char* argv[]) {

    std::vector<so::PreProcesso*> processos = so::parsers::Processos();


    for (const auto& processo : processos) {
        std::cout << "Tempo de inicializacao: " << processo->tempo_inicializacao << "\n";
        std::cout << "Prioridade: " << processo->prioridade << "\n";
        std::cout << "Tempo de processador: " << processo->tempo_processador << "\n";
        std::cout << "Tamanho maximo do conjunto de trabalho: " << processo->tamanho_max_conjunto_trabalho << "\n";
        std::cout << "Requisicao da impressora: " << processo->requisicao_impressora << "\n";
        std::cout << "Requisicao do scanner: " << processo->requisicao_scanner << "\n";
        std::cout << "Requisicao do modem: " << processo->requisicao_modem << "\n";
        std::cout << "Requisicao do disco SATA: " << processo->requisicao_disco_sata << "\n";
        std::cout << "--------------------------\n";
    }

    return 0;
}
