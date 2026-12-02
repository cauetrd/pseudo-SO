#include "parsers/input_parser.hpp"
#include "pseudo_so/arquivos.hpp"
#include "pseudo_so/dispatcher.hpp"

#include <exception>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    if (argc > 4) {
        std::cerr << "Uso: " << argv[0]
                  << " [arquivo_processos] [arquivo_files] [arquivo_strings]\n";
        return 2;
    }

    const std::string caminho_processos =
        argc > 1 ? argv[1] : "input_files/processes.txt";
    const std::string caminho_arquivos =
        argc > 2 ? argv[2] : "input_files/files.txt";
    const std::string caminho_strings =
        argc > 3 ? argv[3] : "input_files/string.txt";

    try {
        // os parsers validam os arquivos antes de iniciar qualquer simulação
        const so::parsers::ResultadoLeituraProcessos leitura_processos =
            so::parsers::ler_arquivo_processos(caminho_processos);
        if (!leitura_processos.sucesso) {
            throw std::runtime_error(leitura_processos.mensagem);
        }

        const so::ConfiguracaoDisco configuracao_disco =
            so::parsers::ler_arquivo_operacoes(caminho_arquivos);

        const so::parsers::ResultadoLeituraStrings leitura_strings =
            so::parsers::ler_arquivo_strings(
                caminho_strings, leitura_processos.processos.size());
        if (!leitura_strings.sucesso) {
            throw std::runtime_error(leitura_strings.mensagem);
        }


        // instanciando o sistema de arquivos e o despachante

        so::SistemaArquivos sistema_arquivos(configuracao_disco);

        so::dispatcher despachante;
        std::vector<so::Processo> processos_para_arquivos;
        processos_para_arquivos.reserve(leitura_processos.processos.size());

        // o dispatcher mantém os processos da simulaçã essa cópia fornece os dados ao sistema de arquivos
        
        for (std::size_t i = 0; i < leitura_processos.processos.size(); ++i) {
            const so::parsers::DadosProcessoEntrada& processo =
                leitura_processos.processos[i];
            const so::ResultadoCriacaoProcesso criado =
                despachante.criar_processo(
                processo.instante_inicializacao,
                processo.prioridade,
                processo.tempo_cpu,
                processo.working_set,
                processo.recursos,
                leitura_strings.referencias_por_pid[i]);

            if (criado.pid != processo.pid) {
                throw std::logic_error(
                    "PID do despachante divergiu do PID de entrada");
            }

            if (processo.working_set_valido) {
                processos_para_arquivos.emplace_back(
                    processo.pid,
                    processo.prioridade,
                    processo.tempo_cpu,
                    processo.instante_inicializacao,
                    processo.working_set,
                    processo.recursos.impressoras > 0,
                    processo.recursos.scanners > 0,
                    processo.recursos.modems > 0,
                    processo.recursos.dispositivos_sata > 0);
            }
        }

        // primeiro executa a simulação de CPU e memória; depois processa as operações de disco

        despachante.executar(std::cout);
        sistema_arquivos.executar_todas(
            configuracao_disco.operacoes,
            processos_para_arquivos,
            std::cout);
        sistema_arquivos.imprimir_mapa(std::cout);

        
        // consulta as faltas por PID para reportar inclusive processos sem faltas

        const std::map<int, int> faltas =
            despachante.consultar_faltas_por_pid();
        std::cout << "Numero de faltas de paginas por processo:\n";
        for (const so::parsers::DadosProcessoEntrada& processo :
             leitura_processos.processos) {
            if (!processo.working_set_valido) {
                std::cout << "P" << processo.pid
                          << ": processo ignorado: exigiu memória impossível\n";
                continue;
            }
            const auto total = faltas.find(processo.pid);
            std::cout << "P" << processo.pid << " = "
                      << (total == faltas.end() ? 0 : total->second)
                      << " faltas de paginas\n";
        }
    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
        return 1;
    }

    return 0;
}
