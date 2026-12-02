#include "pseudo_so/escalonador.hpp"
#include "pseudo_so/constantes.hpp"

#include <stdexcept>

void so::escalonador::ajeitar_filas(int instante_atual) {
    for (int prioridade = 2; prioridade <= 3; ++prioridade) {
        while (!filas.vazia(prioridade) &&
               instante_atual - filas.instante_entrada_cabeca(prioridade) >=
                   so::limite_espera) {
            so::Processo* processo = filas.desenfileirar(prioridade);
            if (processo == nullptr) {
                throw std::logic_error("fila nao vazia retornou processo nulo");
            }

            --processo->prioridade_atual;
            if (!filas.enfileirar(*processo, instante_atual)) {
                throw std::logic_error("falha ao reenfileirar processo promovido");
            }
        }
    }
}

bool so::escalonador::adicionar(
    so::Processo& processo,
    int instante_atual) {
    return filas.enfileirar(processo, instante_atual);
}

void so::escalonador::liberar_cpu(int instante_atual) {
    if (processo_executando_atual != nullptr &&
        processo_executando_atual->tempo_cpu_restante > 0 &&
        !filas.enfileirar(*processo_executando_atual, instante_atual)) {
        throw std::logic_error("falha ao reenfileirar processo preemptado");
    }

    processo_executando_atual = nullptr;
    tempo_executando_atual = 0;
}

bool so::escalonador::verificar_termino(int instante_atual) {
    if (processo_executando_atual != nullptr &&
        processo_executando_atual->tempo_cpu_restante <= 0) {
        liberar_cpu(instante_atual);
        return true;
    }
    return false;
}

bool so::escalonador::limite_execucao_atingido(int instante_atual) {
    if (processo_executando_atual != nullptr &&
        processo_executando_atual->prioridade_atual > 0 &&
        tempo_executando_atual >= so::quantum) {
        // Ao consumir todo o quantum, um processo de usuario retorna em uma
        // fila de menor prioridade. A ultima fila permanece no nivel 3.
        if (processo_executando_atual->prioridade_atual < 3) {
            ++processo_executando_atual->prioridade_atual;
        }
        liberar_cpu(instante_atual);
        return true;
    }
    return false;
}

so::Processo* so::escalonador::selecionar_proximo() {
    for (int prioridade = 0; prioridade <= 3; ++prioridade) {
        if (!filas.vazia(prioridade)) {
            processo_executando_atual = filas.desenfileirar(prioridade);
            tempo_executando_atual = 0;
            return processo_executando_atual;
        }
    }
    return nullptr;
}

so::Processo* so::escalonador::preparar_tick(int instante_atual) {
    const bool cpu_livre =
        processo_executando_atual == nullptr ||
        verificar_termino(instante_atual) ||
        limite_execucao_atingido(instante_atual);

    ajeitar_filas(instante_atual);

    if (cpu_livre) {
        return selecionar_proximo();
    }
    return nullptr;
}

void so::escalonador::executar_unidade_cpu() {
    if (processo_executando_atual == nullptr) {
        return;
    }

    ++tempo_executando_atual;
    --processo_executando_atual->tempo_cpu_restante;
}
