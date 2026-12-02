#include "pseudo_so/gerenciador_recursos.hpp"

namespace so {

bool GerenciadorRecursos::possui_quantidade_negativa(
    const RequisicaoRecursos& requisicao) {
    return requisicao.impressoras < 0 || requisicao.scanners < 0 ||
           requisicao.modems < 0 || requisicao.dispositivos_sata < 0;
}

bool GerenciadorRecursos::possui_algum_recurso(
    const RequisicaoRecursos& requisicao) {
    return requisicao.impressoras > 0 || requisicao.scanners > 0 ||
           requisicao.modems > 0 || requisicao.dispositivos_sata > 0;
}

bool GerenciadorRecursos::excede_inventario(
    const RequisicaoRecursos& requisicao) {
    return requisicao.impressoras > inventario_total_recursos.impressoras ||
           requisicao.scanners > inventario_total_recursos.scanners ||
           requisicao.modems > inventario_total_recursos.modems ||
           requisicao.dispositivos_sata >
               inventario_total_recursos.dispositivos_sata;
}

bool GerenciadorRecursos::cabe_nos_disponiveis(
    const RequisicaoRecursos& requisicao) const {
    return requisicao.impressoras <= disponiveis_.impressoras &&
           requisicao.scanners <= disponiveis_.scanners &&
           requisicao.modems <= disponiveis_.modems &&
           requisicao.dispositivos_sata <= disponiveis_.dispositivos_sata;
}

ResultadoRecursos GerenciadorRecursos::avaliar_alocacao(
    int pid,
    int prioridade_inicial,
    const RequisicaoRecursos& requisicao) const {
    if (pid < 0 || pid >= 1000 || prioridade_inicial < 0 ||
        prioridade_inicial > 3 || possui_quantidade_negativa(requisicao)) {
        return {StatusRecursos::dados_invalidos};
    }
    if (excede_inventario(requisicao) ||
        (prioridade_inicial == 0 && possui_algum_recurso(requisicao))) {
        return {StatusRecursos::pedido_impossivel};
    }
    if (alocacoes_.count(pid) != 0 || pids_finalizados_.count(pid) != 0) {
        return {StatusRecursos::pid_duplicado};
    }
    if (!cabe_nos_disponiveis(requisicao)) {
        return {StatusRecursos::indisponivel_temporariamente};
    }
    return {StatusRecursos::sucesso};
}

ResultadoRecursos GerenciadorRecursos::alocar(
    int pid,
    int prioridade_inicial,
    const RequisicaoRecursos& requisicao) {
    const ResultadoRecursos avaliacao =
        avaliar_alocacao(pid, prioridade_inicial, requisicao);
    if (avaliacao.status != StatusRecursos::sucesso) {
        return avaliacao;
    }

    // A alteração só ocorre depois que todos os quatro tipos foram validados.
    disponiveis_.impressoras -= requisicao.impressoras;
    disponiveis_.scanners -= requisicao.scanners;
    disponiveis_.modems -= requisicao.modems;
    disponiveis_.dispositivos_sata -= requisicao.dispositivos_sata;
    alocacoes_.emplace(pid, requisicao);
    return {StatusRecursos::sucesso};
}

void GerenciadorRecursos::devolver(const RequisicaoRecursos& requisicao) {
    disponiveis_.impressoras += requisicao.impressoras;
    disponiveis_.scanners += requisicao.scanners;
    disponiveis_.modems += requisicao.modems;
    disponiveis_.dispositivos_sata += requisicao.dispositivos_sata;
}

ResultadoRecursos GerenciadorRecursos::liberar(int pid) {
    auto alocacao = alocacoes_.find(pid);
    if (alocacao == alocacoes_.end()) {
        return {pids_finalizados_.count(pid) != 0
                    ? StatusRecursos::processo_finalizado
                    : StatusRecursos::pid_desconhecido};
    }
    devolver(alocacao->second);
    alocacoes_.erase(alocacao);
    pids_finalizados_.insert(pid);
    return {StatusRecursos::sucesso};
}

ResultadoRecursos GerenciadorRecursos::cancelar_alocacao(int pid) {
    auto alocacao = alocacoes_.find(pid);
    if (alocacao == alocacoes_.end()) {
        return {StatusRecursos::pid_desconhecido};
    }
    devolver(alocacao->second);
    alocacoes_.erase(alocacao);
    return {StatusRecursos::sucesso};
}

RequisicaoRecursos GerenciadorRecursos::consultar_disponiveis() const {
    return disponiveis_;
}

std::optional<RequisicaoRecursos>
GerenciadorRecursos::consultar_alocacao(int pid) const {
    auto alocacao = alocacoes_.find(pid);
    if (alocacao == alocacoes_.end()) {
        return std::nullopt;
    }
    return alocacao->second;
}

bool GerenciadorRecursos::processo_alocado(int pid) const {
    return alocacoes_.count(pid) != 0;
}

bool GerenciadorRecursos::invariantes_validas() const {
    if (disponiveis_.impressoras < 0 || disponiveis_.scanners < 0 ||
        disponiveis_.modems < 0 || disponiveis_.dispositivos_sata < 0) {
        return false;
    }

    RequisicaoRecursos soma = disponiveis_;
    for (const auto& [pid, requisicao] : alocacoes_) {
        (void)pid;
        soma.impressoras += requisicao.impressoras;
        soma.scanners += requisicao.scanners;
        soma.modems += requisicao.modems;
        soma.dispositivos_sata += requisicao.dispositivos_sata;
    }
    return soma.impressoras == inventario_total_recursos.impressoras &&
           soma.scanners == inventario_total_recursos.scanners &&
           soma.modems == inventario_total_recursos.modems &&
           soma.dispositivos_sata ==
               inventario_total_recursos.dispositivos_sata;
}

} // namespace so
