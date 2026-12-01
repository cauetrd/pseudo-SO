#ifndef PSEUDO_SO_ESCALONADOR_HPP
#define PSEUDO_SO_ESCALONADOR_HPP

#include "pseudo_so/processo.hpp"
#include "pseudo_so/filas.hpp"

#include <queue>
#include <unordered_set>

namespace so { 
        struct escalonador {
        private:
        so::Filas filas;
        
        public:
        so::Processo* processo_executando_atual = nullptr;

        int instante_atual = 0;
        int tempo_executando_atual = 0;
        void liberar_cpu();
        
        void ajeitar_filas();
        void passar_tempo();
        bool verificar_termino();
        bool limite_execucao_atingido();

        so::Processo* alocar();

    };


}

#endif