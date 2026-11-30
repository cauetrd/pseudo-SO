#ifndef PSEUDO_SO_ESCALONADOR_HPP
#define PSEUDO_SO_ESCALONADOR_HPP

#include "pseudo_so/tipos.hpp"

#include <queue>
#include <unordered_set>

namespace so { struct escalonador {
        
        so::Processo* processo_executando_atual = nullptr;

        int instante_atual = 0;
        int tempo_executando_atual = 0;
        void liberar_cpu();
        
        std::queue<so::Processo*> fila[4];

        void adicionar(so::Processo& processo);
        void ajeitar_filas();
        void passar_tempo();
        bool verificar_termino();
        bool limite_execucao_atingido();

        so::Processo* alocar();
    private:
        void enfileirar(so::Processo& processo);
        std::unordered_set<int> ids_adicionados;

    };


}

#endif