#include "pseudo_so/gerenciador_memoria.hpp"

#include <algorithm>
#include <limits>

namespace so {

GerenciadorMemoria::GerenciadorMemoria()
    : frames_(quantidade_frames) {}

std::pair<int, int> GerenciadorMemoria::limites_particao(
    int prioridade_inicial) const {
    if (prioridade_inicial == 0) {
        return {0, frames_tempo_real};
    }
    return {frames_tempo_real, quantidade_frames};
}

int GerenciadorMemoria::contar_frames_livres(int inicio, int fim) const {
    int livres = 0;
    for (int indice = inicio; indice < fim; ++indice) {
        if (!frames_[indice].pid.has_value()) {
            ++livres;
        }
    }
    return livres;
}

ResultadoMemoria GerenciadorMemoria::avaliar_admissao(
    int pid,
    int prioridade_inicial,
    int working_set,
    const std::vector<int>& referencias) const {
    if (pid < 0 || pid >= 1000 || prioridade_inicial < 0 ||
        prioridade_inicial > 3 || working_set <= 0) {
        return {StatusMemoria::dados_invalidos};
    }

    const int capacidade = prioridade_inicial == 0
        ? frames_tempo_real
        : frames_usuario;
    if (working_set > capacidade ||
        std::any_of(referencias.begin(), referencias.end(),
                    [](int pagina) { return pagina < 0; })) {
        return {StatusMemoria::dados_invalidos};
    }

    if (processos_ativos_.count(pid) != 0 || historico_.count(pid) != 0) {
        return {StatusMemoria::pid_duplicado};
    }

    const auto [inicio, fim] = limites_particao(prioridade_inicial);
    if (contar_frames_livres(inicio, fim) < working_set) {
        return {StatusMemoria::indisponivel_temporariamente};
    }
    return {StatusMemoria::sucesso};
}

ResultadoMemoria GerenciadorMemoria::admitir(
    int pid,
    int prioridade_inicial,
    int working_set,
    const std::vector<int>& referencias) {
    const ResultadoMemoria avaliacao = avaliar_admissao(
        pid, prioridade_inicial, working_set, referencias);
    if (avaliacao.status != StatusMemoria::sucesso) {
        return avaliacao;
    }

    EstadoProcesso estado;
    estado.prioridade_inicial = prioridade_inicial;
    estado.working_set = working_set;
    estado.referencias = referencias;

    const auto [inicio, fim] = limites_particao(prioridade_inicial);
    for (int indice = inicio;
         indice < fim && static_cast<int>(estado.frames_reservados.size()) < working_set;
         ++indice) {
        if (!frames_[indice].pid.has_value()) {
            frames_[indice].pid = pid;
            estado.frames_reservados.push_back(indice);
        }
    }

    // A primeira página é pré-carregada gratuitamente, sem avançar o cursor.
    if (!referencias.empty()) {
        const int primeira_pagina = referencias.front();
        const int primeiro_frame = estado.frames_reservados.front();
        frames_[primeiro_frame].pagina = primeira_pagina;
        estado.relogio_lru = 1;
        estado.paginas_residentes.emplace(
            primeira_pagina,
            PaginaResidente{primeiro_frame, estado.relogio_lru});
    }

    processos_ativos_.emplace(pid, std::move(estado));
    atualizar_historico(pid);
    return {StatusMemoria::sucesso};
}

ResultadoAcessoPagina GerenciadorMemoria::acessar_pagina(int pid, int pagina) {
    if (pagina < 0) {
        return {StatusAcessoPagina::dados_invalidos, std::nullopt, std::nullopt};
    }

    auto processo = processos_ativos_.find(pid);
    if (processo == processos_ativos_.end()) {
        const StatusAcessoPagina status = historico_.count(pid) != 0
            ? StatusAcessoPagina::processo_finalizado
            : StatusAcessoPagina::pid_desconhecido;
        return {status, std::nullopt, std::nullopt};
    }

    EstadoProcesso& estado = processo->second;
    ++estado.relogio_lru;
    auto residente = estado.paginas_residentes.find(pagina);
    if (residente != estado.paginas_residentes.end()) {
        residente->second.ultima_utilizacao = estado.relogio_lru;
        return {StatusAcessoPagina::hit, residente->second.frame, std::nullopt};
    }

    ++estado.faltas_pagina;
    int frame_escolhido = -1;
    for (int frame : estado.frames_reservados) {
        if (!frames_[frame].pagina.has_value()) {
            frame_escolhido = frame;
            break;
        }
    }

    std::optional<int> pagina_vitima;
    if (frame_escolhido < 0) {
        auto vitima = std::min_element(
            estado.paginas_residentes.begin(),
            estado.paginas_residentes.end(),
            [](const auto& esquerda, const auto& direita) {
                if (esquerda.second.ultima_utilizacao !=
                    direita.second.ultima_utilizacao) {
                    return esquerda.second.ultima_utilizacao <
                           direita.second.ultima_utilizacao;
                }
                return esquerda.second.frame < direita.second.frame;
            });
        pagina_vitima = vitima->first;
        frame_escolhido = vitima->second.frame;
        estado.paginas_residentes.erase(vitima);
    }

    frames_[frame_escolhido].pagina = pagina;
    estado.paginas_residentes.emplace(
        pagina,
        PaginaResidente{frame_escolhido, estado.relogio_lru});
    atualizar_historico(pid);
    return {StatusAcessoPagina::falta, frame_escolhido, pagina_vitima};
}

std::vector<ResultadoAcessoPagina> GerenciadorMemoria::processar_referencias_ate(
    int pid,
    std::size_t total_referencias_processadas) {
    std::vector<ResultadoAcessoPagina> resultados;
    auto processo = processos_ativos_.find(pid);
    if (processo == processos_ativos_.end()) {
        const StatusAcessoPagina status = historico_.count(pid) != 0
            ? StatusAcessoPagina::processo_finalizado
            : StatusAcessoPagina::pid_desconhecido;
        resultados.push_back({status, std::nullopt, std::nullopt});
        return resultados;
    }

    EstadoProcesso& estado = processo->second;
    const std::size_t alvo = std::min(
        total_referencias_processadas, estado.referencias.size());
    while (estado.cursor_referencias < alvo) {
        const int pagina = estado.referencias[estado.cursor_referencias];
        resultados.push_back(acessar_pagina(pid, pagina));
        ++estado.cursor_referencias;
    }
    atualizar_historico(pid);
    return resultados;
}

std::vector<ResultadoAcessoPagina>
GerenciadorMemoria::processar_referencias_do_tick(
    int pid,
    int ticks_consumidos,
    int tempo_cpu_total) {
    if (ticks_consumidos < 0 || tempo_cpu_total <= 0) {
        return {{StatusAcessoPagina::dados_invalidos,
                 std::nullopt,
                 std::nullopt}};
    }

    auto processo = processos_ativos_.find(pid);
    if (processo == processos_ativos_.end()) {
        const StatusAcessoPagina status = historico_.count(pid) != 0
            ? StatusAcessoPagina::processo_finalizado
            : StatusAcessoPagina::pid_desconhecido;
        return {{status, std::nullopt, std::nullopt}};
    }

    const std::size_t quantidade = processo->second.referencias.size();
    std::size_t alvo = quantidade;
    if (ticks_consumidos < tempo_cpu_total) {
        // A decomposição evita multiplicação grande antes da divisão.
        const std::size_t ticks = static_cast<std::size_t>(ticks_consumidos);
        const std::size_t tempo = static_cast<std::size_t>(tempo_cpu_total);
        alvo = (quantidade / tempo) * ticks +
               ((quantidade % tempo) * ticks) / tempo;
    }
    return processar_referencias_ate(pid, alvo);
}

void GerenciadorMemoria::atualizar_historico(int pid) {
    const EstadoProcesso& estado = processos_ativos_.at(pid);
    historico_[pid] = ResumoProcessoMemoria{
        pid,
        estado.prioridade_inicial,
        estado.working_set,
        estado.frames_reservados,
        estado.cursor_referencias,
        estado.faltas_pagina,
        false};
}

void GerenciadorMemoria::liberar_frames_do_processo(
    const EstadoProcesso& estado) {
    for (int frame : estado.frames_reservados) {
        frames_[frame].pid.reset();
        frames_[frame].pagina.reset();
    }
}

ResultadoMemoria GerenciadorMemoria::liberar(int pid) {
    auto processo = processos_ativos_.find(pid);
    if (processo == processos_ativos_.end()) {
        return {historico_.count(pid) != 0
                    ? StatusMemoria::processo_finalizado
                    : StatusMemoria::pid_desconhecido};
    }

    atualizar_historico(pid);
    historico_[pid].finalizado = true;
    liberar_frames_do_processo(processo->second);
    processos_ativos_.erase(processo);
    return {StatusMemoria::sucesso};
}

ResultadoMemoria GerenciadorMemoria::cancelar_admissao(int pid) {
    auto processo = processos_ativos_.find(pid);
    if (processo == processos_ativos_.end()) {
        return {StatusMemoria::pid_desconhecido};
    }
    liberar_frames_do_processo(processo->second);
    processos_ativos_.erase(processo);
    historico_.erase(pid);
    return {StatusMemoria::sucesso};
}

int GerenciadorMemoria::frames_livres_tempo_real() const {
    return contar_frames_livres(0, frames_tempo_real);
}

int GerenciadorMemoria::frames_livres_usuario() const {
    return contar_frames_livres(frames_tempo_real, quantidade_frames);
}

std::vector<EstadoFrameMemoria> GerenciadorMemoria::consultar_frames() const {
    std::vector<EstadoFrameMemoria> resultado;
    resultado.reserve(frames_.size());
    for (std::size_t indice = 0; indice < frames_.size(); ++indice) {
        resultado.push_back({static_cast<int>(indice),
                             frames_[indice].pid,
                             frames_[indice].pagina});
    }
    return resultado;
}

std::optional<ResumoProcessoMemoria>
GerenciadorMemoria::consultar_processo(int pid) const {
    auto resumo = historico_.find(pid);
    if (resumo == historico_.end()) {
        return std::nullopt;
    }
    return resumo->second;
}

std::map<int, int> GerenciadorMemoria::consultar_faltas_por_pid() const {
    std::map<int, int> faltas;
    for (const auto& [pid, resumo] : historico_) {
        faltas.emplace(pid, resumo.faltas_pagina);
    }
    return faltas;
}

bool GerenciadorMemoria::processo_ativo(int pid) const {
    return processos_ativos_.count(pid) != 0;
}

bool GerenciadorMemoria::invariantes_validas() const {
    for (int indice = 0; indice < quantidade_frames; ++indice) {
        const FrameInterno& frame = frames_[indice];
        if (!frame.pid.has_value() && frame.pagina.has_value()) {
            return false;
        }
        if (frame.pid.has_value()) {
            auto processo = processos_ativos_.find(*frame.pid);
            if (processo == processos_ativos_.end() ||
                std::find(processo->second.frames_reservados.begin(),
                          processo->second.frames_reservados.end(),
                          indice) == processo->second.frames_reservados.end()) {
                return false;
            }
            const bool deve_ser_tempo_real =
                processo->second.prioridade_inicial == 0;
            if (deve_ser_tempo_real != (indice < frames_tempo_real)) {
                return false;
            }
        }
    }

    for (const auto& [pid, estado] : processos_ativos_) {
        if (static_cast<int>(estado.frames_reservados.size()) !=
            estado.working_set) {
            return false;
        }
        for (const auto& [pagina, residente] : estado.paginas_residentes) {
            const FrameInterno& frame = frames_[residente.frame];
            if (frame.pid != pid || frame.pagina != pagina) {
                return false;
            }
        }
    }
    return true;
}

} // namespace so
