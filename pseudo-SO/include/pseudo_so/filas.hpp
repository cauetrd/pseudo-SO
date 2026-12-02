#ifndef PSEUDO_SO_FILAS_HPP
#define PSEUDO_SO_FILAS_HPP

#include "pseudo_so/processo.hpp"
#include <queue>
#include <unordered_set>
#include <iostream>
#include "pseudo_so/constantes.hpp"

namespace so {
    class Filas {
        
        private:
        std::unordered_set<int> processos_prontos;
        std::queue<so::Processo*> filas_usuario[3];
        std::queue<so::Processo*> fila_tempo_real;
    

        public:
        
        bool enfileirar(so::Processo& processo, int instante_atual);
        so::Processo* desenfileirar(int prioridade);
        bool vazia(int prioridade); 
        int instante_entrada_cabeca(int prioridade);
        
    };
}

#endif