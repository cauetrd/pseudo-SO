#include "pseudo_so/escalonador.hpp"

#include <iostream>


void so::escalonador::adicionar(so::Processo& processo) {
    int prioridade = processo.prioridade_atual;
    
    if (processo.id < 0 || prioridade < 0 || prioridade > 3 ||
        processo.prioridade_inicial != prioridade ||
        processo.tempo_cpu_total <= 0 ||
        processo.tempo_cpu_restante != processo.tempo_cpu_total) {
        throw std::invalid_argument("dados de processo invalidos");
    }
    
    if (ids_adicionados.count(processo.id) != 0) {
        throw std::invalid_argument("PID duplicado");
    }
    
    if (ids_adicionados.size() >= 1000) {
        throw std::invalid_argument("limite de processos excedido");
    }

    ids_adicionados.insert(processo.id);
    enfileirar(processo);
}

void so::escalonador::enfileirar(so::Processo& processo) {
    processo.instante_entrou_fila = instante_atual;
    fila[processo.prioridade_atual].push(&processo);
}

void so::escalonador::ajeitar_filas() {
    // como as filas estão em fifo, os processos antigos estão sempre na frente, e basta ver o tempo deles para ajeitar;
    // como a fila de prioridade 1 não cai para de tempo real, só é necessário ajeitar as filas 2 e 3;

    for(int prioridade = 2; prioridade <=3; prioridade++) {
        auto& fila_prioridade = fila[prioridade];
        while(!fila_prioridade.empty() && (instante_atual - fila_prioridade.front()->instante_entrou_fila) >= so::limite_espera) {
            auto* processo = fila_prioridade.front();
            fila_prioridade.pop();
            processo->prioridade_atual--;
            enfileirar(*processo);
        }
    }
}

void so::escalonador::liberar_cpu() {
    if(processo_executando_atual && processo_executando_atual->tempo_cpu_restante >0){

        // ver com a galera se ao devolver um processo pra fila ele deve perder prioridade
        if (processo_executando_atual->prioridade_atual < 3) {
            processo_executando_atual->prioridade_atual++;
        }

        enfileirar(*processo_executando_atual); // devolvendo o processo para a fila
    }
    else{
        ids_adicionados.erase(processo_executando_atual->id);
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
        if(!fila[prioridade].empty()) {
            auto* processo = fila[prioridade].front();
            fila[prioridade].pop();
            return processo;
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