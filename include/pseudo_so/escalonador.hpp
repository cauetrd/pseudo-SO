#ifndef PSEUDO_SO_ESCALONADOR_HPP
#define PSEUDO_SO_ESCALONADOR_HPP

#include "pseudo_so/processo.hpp"
#include "pseudo_so/filas.hpp"

namespace so { 
        struct escalonador {
        private:
        so::Filas filas;
        
        public:
        so::Processo* processo_executando_atual = nullptr;

        int tempo_executando_atual = 0;
        void liberar_cpu(int instante_atual);
        
        bool adicionar(so::Processo& processo, int instante_atual);
        void ajeitar_filas(int instante_atual);
        so::Processo* preparar_tick(int instante_atual);
        void executar_unidade_cpu();
        bool verificar_termino(int instante_atual);
        bool limite_execucao_atingido(int instante_atual);

        so::Processo* selecionar_proximo();

    };


}

#endif