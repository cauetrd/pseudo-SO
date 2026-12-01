#include "pseudo_so/filas.hpp"

bool so::Filas::enfileirar(so::Processo& processo, int instante_atual) {
            if (processos_prontos.size() == so::limite_processos) {
                std::cerr << "Limite de processos atingido" << std::endl;
                return false;
            }

            if (processos_prontos.count(processo.id)) {
                std::cerr << "Processo já está enfileirado" << std::endl;
                return false;
            }
            
            int prioridade = processo.prioridade_atual;

            if(prioridade < 0 || prioridade > 3){
                std::cerr << "Prioridade inválida" << std::endl;
                return false;
            }
            
            processos_prontos.insert(processo.id);
            processo.instante_entrou_fila = instante_atual;

            if(prioridade == 0){
                fila_tempo_real.push(&processo);
                return true;
            }
            

            filas_usuario[prioridade-1].push(&processo);

            return true;
        }
    
so::Processo* so::Filas::desenfileirar(int prioridade) {
            
            if (prioridade < 0 || prioridade > 3) {
                std::cerr << "Prioridade inválida" << std::endl;
                return nullptr;
            }   

            if (prioridade == 0) {
                if (fila_tempo_real.empty()) {
                    std::cerr << "Fila de tempo real vazia" << std::endl;
                    return nullptr;
                }
                so::Processo* processo = fila_tempo_real.front();
                fila_tempo_real.pop();
                processos_prontos.erase(processo->id);
                return processo;
            }

            if (filas_usuario[prioridade-1].empty()) {
                std::cerr << "Fila de usuário vazia" << std::endl;
                return nullptr;
            }
            so::Processo* processo = filas_usuario[prioridade-1].front();
            filas_usuario[prioridade-1].pop();
            processos_prontos.erase(processo->id);
            return processo;
        }
        
bool so::Filas::vazia(int prioridade){
            if (prioridade < 0 || prioridade > 3) {
                std::cerr << "Prioridade inválida" << std::endl;
                throw std::invalid_argument("Prioridade inválida"); 
            }
    
            if (prioridade == 0) {
                return fila_tempo_real.empty();
            }
    
            return filas_usuario[prioridade-1].empty();
        }

int so::Filas::instante_entrada_cabeca(int prioridade) {
    if (prioridade < 0 || prioridade > 3) {
        std::cerr << "Prioridade inválida" << std::endl;
        return -1;
    }

    if (prioridade == 0) {
        if (fila_tempo_real.empty()) {
            std::cerr << "Fila de tempo real vazia" << std::endl;
            return -1;
        }
        return fila_tempo_real.front()->instante_entrou_fila;
    }

    if (filas_usuario[prioridade-1].empty()) {
        std::cerr << "Fila de usuário vazia" << std::endl;
        return -1;
    }
    return filas_usuario[prioridade-1].front()->instante_entrou_fila;
}
    