#include "parsers/processes_parser.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>



std::vector<so::PreProcesso*> so::parsers::Processos(const std::string& path) {
	std::ifstream arquivo(path);
	
    if (!arquivo) {
		throw std::runtime_error("Erro ao abrir arquivo: " + path);
	}

	std::vector<so::PreProcesso*> processos;
	std::string linha;
	std::size_t num_linha = 0;

	while (std::getline(arquivo, linha)) {
		num_linha++;
		if (linha.find_first_not_of(" \t\r\n") == std::string::npos) {
			continue;
		}

		std::istringstream linha_dados(linha);

        int valores[8];

        //formato:
       
        /*
        <tempo de inicialização>, <prioridade>, <tempo de processador>, <tamanho máximo do conjunto de trabalho>,
        <requisição da impressora>, <requisição do scanner>,
        <requisição do modem>, <requisição do disco SATA>
        */
		
        for (int i = 0; i < 8; ++i) {
			std::string campo;
			if (!std::getline(linha_dados, campo, ',')) {
				throw std::runtime_error("Número incorreto de valores na linha " +
										 std::to_string(num_linha));
			}
			std::istringstream fluxo_valor(campo);
			char caractere_extra;
			if (!(fluxo_valor >> valores[i]) || (fluxo_valor >> caractere_extra)) {
				throw std::runtime_error("Valor inteiro inválido na linha " +
										 std::to_string(num_linha));
			}
		}

		std::string campo_extra;
		if (std::getline(linha_dados, campo_extra, ',')) {
			throw std::runtime_error("Número incorreto de valores na linha " +
									 std::to_string(num_linha));
		}

        so::PreProcesso* processo = new so::PreProcesso();
        processo->tempo_inicializacao = valores[0];
        processo->prioridade = valores[1];
        processo->tempo_processador = valores[2];
        processo->tamanho_max_conjunto_trabalho = valores[3];
        processo->requisicao_impressora = valores[4];
        processo->requisicao_scanner = valores[5];
        processo->requisicao_modem = valores[6];
        processo->requisicao_disco_sata = valores[7];

        processos.push_back(processo);
	}
	return processos;
}
