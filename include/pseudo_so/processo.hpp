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
    Processo(int id, int prioridade, int tempo_cpu_total)
        : id(id),
          prioridade_inicial(prioridade),
          prioridade_atual(prioridade),
          tempo_cpu_total(tempo_cpu_total),
          tempo_cpu_restante(tempo_cpu_total),
          instante_entrou_fila(0) {
            if (id < 0 || prioridade < 0 || prioridade > 3 ||
                tempo_cpu_total <= 0) {
                throw std::invalid_argument("dados de processo invalidos");
            }
          }
};

}

#endif