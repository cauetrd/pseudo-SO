#ifndef PSEUDO_SO_PROCESSO_HPP
#define PSEUDO_SO_PROCESSO_HPP

#include <stdexcept>

namespace so {


struct Processo {
    int id;
    int prioridade_inicial;
    int prioridade_atual;
    int tempo_cpu_total;
    int tempo_cpu_restante;
    int instante_entrou_fila;

    int tempo_inicializacao;
    int tamanho_max_conjunto_trabalho;
    bool requisicao_impressora;
    bool requisicao_scanner;
    bool requisicao_modem;
    bool requisicao_disco_SATA;

    Processo(int id, int prioridade, int tempo_cpu_total, int tempo_inicializacao, int tamanho_max_conjunto_trabalho,
             bool requisicao_impressora, bool requisicao_scanner, bool requisicao_modem, bool requisicao_disco_SATA)
        : id(id),
          prioridade_inicial(prioridade),
          prioridade_atual(prioridade),
          tempo_cpu_total(tempo_cpu_total),
          tempo_cpu_restante(tempo_cpu_total),
          instante_entrou_fila(0),
          tempo_inicializacao(tempo_inicializacao),
          tamanho_max_conjunto_trabalho(tamanho_max_conjunto_trabalho),
          requisicao_impressora(requisicao_impressora),
          requisicao_scanner(requisicao_scanner),
          requisicao_modem(requisicao_modem),
          requisicao_disco_SATA(requisicao_disco_SATA) {
            if (id < 0 || prioridade < 0 || prioridade > 3 ||
                tempo_cpu_total <= 0) {
                throw std::invalid_argument("dados de processo invalidos");
            }
          }
};

}

#endif