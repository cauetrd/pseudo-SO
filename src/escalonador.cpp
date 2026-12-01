#include "pseudo_so/escalonador.hpp"
#include "pseudo_so/processo.hpp"
#include "pseudo_so/constantes.hpp"

void so::escalonador::ajeitar_filas() {
    // como as filas estão em fifo, os processos antigos estão sempre na frente, e basta ver o tempo deles para ajeitar;
    // como a fila de prioridade 1 não cai para de tempo real, só é necessário ajeitar as filas 2 e 3;

    for(int prioridade = 2; prioridade <=3; prioridade++) {
        while(! (filas.vazia(prioridade)) && (instante_atual - filas.instante_entrada_cabeca(prioridade)) >= so::limite_espera) {
            so::Processo* processo = filas.desenfileirar(prioridade);
            if (processo) {
                processo->prioridade_atual--;
                processo->instante_entrou_fila = instante_atual;
                filas.enfileirar(*processo);
            }
        }
    }
}

void so::escalonador::liberar_cpu() {
    if(processo_executando_atual && processo_executando_atual->tempo_cpu_restante >0){

        // ver com a galera se ao devolver um processo pra fila ele deve perder prioridade
        // if (processo_executando_atual->prioridade_atual < 3) {
        //     processo_executando_atual->prioridade_atual++;
        // }

        filas.enfileirar(*processo_executando_atual); // devolvendo o processo para a fila
    }

    processo_executando_atual = nullptr;
    tempo_executando_atual = 0;
}

bool so::escalonador::verificar_termino() {
    if(processo_executando_atual && processo_executando_atual->tempo_cpu_restante <= 0) {
        liberar_cpu(); //liverando a CPU
        return true;
    }
    return false;
}

bool so::escalonador::limite_execucao_atingido() {
    if(processo_executando_atual && processo_executando_atual->prioridade_atual > 0 && tempo_executando_atual >= so::quantum) {
        liberar_cpu(); // liberou a CPU
        return true;
    }
    return false;
}


//tenta todas as filas por ordem de prioridade, se não conseguir, não aloca ninguém
so::Processo* so::escalonador::alocar() {
    for(int prioridade = 0; prioridade <= 3; prioridade++) {
        if(!filas.vazia(prioridade)) {
            so::Processo* processo = filas.desenfileirar(prioridade);
            
            processo_executando_atual = processo;
            return processo_executando_atual;
        }
    }
    return nullptr;
}

void so::escalonador::passar_tempo() {

    
    bool cpu_livre = (processo_executando_atual == nullptr) ||
    verificar_termino() || 
    limite_execucao_atingido();
    
    
    ajeitar_filas();
    
    if(cpu_livre){
        processo_executando_atual = alocar();
    }
    
    instante_atual++;
    
    if(processo_executando_atual) {
        tempo_executando_atual++;
        processo_executando_atual->tempo_cpu_restante--;
    }
    
}