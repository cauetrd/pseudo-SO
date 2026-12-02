#include "pseudo_so/controlador_admissao.hpp"

#include <algorithm>
#include <stdexcept>
#include <sstream>


namespace so {

ControladorAdmissao::ControladorAdmissao(
    GerenciadorMemoria& memoria,
    GerenciadorRecursos& recursos,
    escalonador& escalonador_processos)
    : memoria_(memoria),
      recursos_(recursos),
      escalonador_(escalonador_processos) {}

bool ControladorAdmissao::status_memoria_permanente(StatusMemoria status) {
    return status == StatusMemoria::dados_invalidos ||
           status == StatusMemoria::pid_duplicado ||
           status == StatusMemoria::processo_finalizado;
}

bool ControladorAdmissao::status_recursos_permanente(StatusRecursos status) {
    return status == StatusRecursos::dados_invalidos ||
           status == StatusRecursos::pedido_impossivel ||
           status == StatusRecursos::pid_duplicado ||
           status == StatusRecursos::processo_finalizado;
}

MotivoEspera ControladorAdmissao::determinar_motivo(
    StatusMemoria memoria,
    StatusRecursos recursos) const {
    const bool falta_memoria =
        memoria == StatusMemoria::indisponivel_temporariamente;
    const bool falta_recursos =
        recursos == StatusRecursos::indisponivel_temporariamente;
    if (falta_memoria && falta_recursos) {
        return MotivoEspera::memoria_e_recursos;
    }
    if (falta_memoria) {
        return MotivoEspera::memoria;
    }
    if (falta_recursos) {
        return MotivoEspera::recursos;
    }
    return MotivoEspera::nenhum;
}

ResultadoSolicitacao ControladorAdmissao::solicitar(
    Processo& processo,
    int instante_chegada,
    int working_set,
    const std::vector<int>& referencias,
    const RequisicaoRecursos& requisicao,
    int instante_atual) {
    if (registros_.count(processo.id) != 0) {
        return {StatusSolicitacao::pid_duplicado, MotivoEspera::nenhum};
    }

    const ResultadoMemoria avaliacao_memoria = memoria_.avaliar_admissao(
        processo.id, processo.prioridade_inicial, working_set, referencias);
    const ResultadoRecursos avaliacao_recursos = recursos_.avaliar_alocacao(
        processo.id, processo.prioridade_inicial, requisicao);
    if (instante_chegada < 0 ||
        status_memoria_permanente(avaliacao_memoria.status) ||
        status_recursos_permanente(avaliacao_recursos.status)) {
        registros_.emplace(
            processo.id,
            RegistroProcesso{&processo,
                             instante_chegada,
                             working_set,
                             referencias,
                             requisicao,
                             EstadoProcessoControlado::rejeitado,
                             MotivoEspera::nenhum});
        return {StatusSolicitacao::rejeitado, MotivoEspera::nenhum};
    }

    MotivoEspera motivo = instante_chegada > instante_atual
        ? MotivoEspera::chegada_futura
        : determinar_motivo(avaliacao_memoria.status,
                            avaliacao_recursos.status);
    registros_.emplace(
        processo.id,
        RegistroProcesso{&processo,
                         instante_chegada,
                         working_set,
                         referencias,
                         requisicao,
                         EstadoProcessoControlado::aguardando,
                         motivo});
    ordem_espera_.push_back(processo.id);

    const std::vector<int> admitidos = reavaliar_espera(instante_atual);
    if (std::find(admitidos.begin(), admitidos.end(), processo.id) !=
        admitidos.end()) {
        return {StatusSolicitacao::admitido, MotivoEspera::nenhum};
    }
    return {StatusSolicitacao::aguardando,
            registros_.at(processo.id).motivo};
}

bool ControladorAdmissao::efetivar_admissao(
    RegistroProcesso& registro,
    int instante_atual) {
    Processo& processo = *registro.processo;
    if (memoria_.admitir(processo.id,
                         processo.prioridade_inicial,
                         registro.working_set,
                         registro.referencias).status != StatusMemoria::sucesso) {
        return false;
    }

    if (recursos_.alocar(processo.id,
                         processo.prioridade_inicial,
                         registro.requisicao).status != StatusRecursos::sucesso) {
        memoria_.cancelar_admissao(processo.id);
        return false;
    }

    if (!escalonador_.adicionar(processo, instante_atual)) {
        recursos_.cancelar_alocacao(processo.id);
        memoria_.cancelar_admissao(processo.id);
        throw std::logic_error(
            "escalonador recusou processo validado para admissao");
    }

    registro.estado = EstadoProcessoControlado::pronto;
    registro.motivo = MotivoEspera::nenhum;
    return true;
}

std::vector<int> ControladorAdmissao::reavaliar_espera(int instante_atual) {
    std::vector<int> admitidos;

    // A varredura mantém a ordem de chegada, mas não bloqueia pedidos menores
    // atrás de um pedido que ainda não cabe integralmente.
    for (int pid : ordem_espera_) {
        RegistroProcesso& registro = registros_.at(pid);
        if (registro.estado != EstadoProcessoControlado::aguardando) {
            continue;
        }
        if (registro.instante_chegada > instante_atual) {
            registro.motivo = MotivoEspera::chegada_futura;
            continue;
        }

        const Processo& processo = *registro.processo;
        const ResultadoMemoria memoria = memoria_.avaliar_admissao(
            processo.id,
            processo.prioridade_inicial,
            registro.working_set,
            registro.referencias);
        const ResultadoRecursos recursos = recursos_.avaliar_alocacao(
            processo.id,
            processo.prioridade_inicial,
            registro.requisicao);

        if (status_memoria_permanente(memoria.status) ||
            status_recursos_permanente(recursos.status)) {
            registro.estado = EstadoProcessoControlado::rejeitado;
            registro.motivo = MotivoEspera::nenhum;
            continue;
        }
        if (memoria.status == StatusMemoria::sucesso &&
            recursos.status == StatusRecursos::sucesso) {
            if (!efetivar_admissao(registro, instante_atual)) {
                throw std::runtime_error(
                    "falha inesperada ao efetivar admissao do PID " +
                    std::to_string(pid));
            }
            admitidos.push_back(pid);
            continue;
        }
        registro.motivo = determinar_motivo(memoria.status, recursos.status);
    }
    return admitidos;
}

std::vector<int> ControladorAdmissao::finalizar(
    int pid,
    int instante_atual) {
    auto registro = registros_.find(pid);
    if (registro == registros_.end() ||
        registro->second.estado != EstadoProcessoControlado::pronto) {
        return {};
    }
    if (memoria_.liberar(pid).status != StatusMemoria::sucesso ||
        recursos_.liberar(pid).status != StatusRecursos::sucesso) {
        return {};
    }
    registro->second.estado = EstadoProcessoControlado::terminado;
    registro->second.motivo = MotivoEspera::nenhum;
    return reavaliar_espera(instante_atual);
}

std::vector<int> ControladorAdmissao::consultar_aguardando() const {
    std::vector<int> aguardando;
    for (int pid : ordem_espera_) {
        if (registros_.at(pid).estado == EstadoProcessoControlado::aguardando) {
            aguardando.push_back(pid);
        }
    }
    return aguardando;
}

std::optional<EstadoProcessoControlado>
ControladorAdmissao::consultar_estado(int pid) const {
    auto registro = registros_.find(pid);
    if (registro == registros_.end()) {
        return std::nullopt;
    }
    return registro->second.estado;
}

std::optional<MotivoEspera>
ControladorAdmissao::consultar_motivo_espera(int pid) const {
    auto registro = registros_.find(pid);
    if (registro == registros_.end()) {
        return std::nullopt;
    }
    return registro->second.motivo;
}

bool ControladorAdmissao::ha_possibilidade_progresso(
    bool existem_eventos_futuros,
    int instante_atual) const {
    if (existem_eventos_futuros) {
        return true;
    }
    for (const auto& [pid, registro] : registros_) {
        (void)pid;
        if (registro.estado == EstadoProcessoControlado::pronto ||
            (registro.estado == EstadoProcessoControlado::aguardando &&
             registro.instante_chegada > instante_atual)) {
            return true;
        }
        if (registro.estado == EstadoProcessoControlado::aguardando) {
            const Processo& processo = *registro.processo;
            if (memoria_.avaliar_admissao(
                    processo.id,
                    processo.prioridade_inicial,
                    registro.working_set,
                    registro.referencias).status == StatusMemoria::sucesso &&
                recursos_.avaliar_alocacao(
                    processo.id,
                    processo.prioridade_inicial,
                    registro.requisicao).status == StatusRecursos::sucesso) {
                return true;
            }
        }
    }
    return false;
}

} // namespace so
