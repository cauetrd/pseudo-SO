#ifndef PSEUDO_SO_TIPOS_HPP
#define PSEUDO_SO_TIPOS_HPP

#include <cstdint>
#include <stdexcept>

namespace so {

    inline constexpr int quantum = 1;
    inline constexpr int limite_espera = 5; // em ms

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