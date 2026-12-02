#include "pseudo_so/dispatcher.hpp"

#include <iostream>
#include <stdexcept>
#include <sstream>

so::dispatcher::dispatcher()
    : controlador_admissao_(memoria_, recursos_, escalonador_) {}

so::ResultadoCriacaoProcesso so::dispatcher::criar_processo(
    int instante_chegada,
    int prioridade,
    int tempo_cpu,
    int working_set,
    const so::RequisicaoRecursos& requisicao,
    const std::vector<int>& referencias) {
    if (processos_.size() >= static_cast<std::size_t>(so::limite_processos)) {
        throw std::invalid_argument("limite de processos excedido");
    }

    // o PID segue a ordem de cadastro, e o deque preserva os endereços usados pelo controlador
    const int pid = static_cast<int>(processos_.size());
    processos_.emplace_back(
        pid,
        prioridade,
        tempo_cpu,
        instante_chegada,
        working_set,
        requisicao.impressoras > 0,
        requisicao.scanners > 0,
        requisicao.modems > 0,
        requisicao.dispositivos_sata > 0);

    Processo& processo = processos_.back();
    const ResultadoSolicitacao solicitacao = controlador_admissao_.solicitar(
        processo,
        instante_chegada,
        working_set,
        referencias,
        requisicao,
        instante_atual_);
    return {pid, solicitacao};
}

void so::dispatcher::imprimir_despacho(
    const so::Processo& processo,
    std::ostream& saida) const {
    const auto memoria = memoria_.consultar_processo(processo.id);
    const std::size_t frames = memoria.has_value()
        ? memoria->frames_reservados.size()
        : 0;

    saida << "dispatcher =>\n"
          << "    PID: " << processo.id << '\n'
          << "    frames: " << frames << '\n'
          << "    priority: " << processo.prioridade_inicial << '\n'
          << "    current priority: " << processo.prioridade_atual << '\n'
          << "    time: " << processo.tempo_cpu_total << '\n'
          << "    printers: " << processo.requisicao_impressora << '\n'
          << "    scanners: " << processo.requisicao_scanner << '\n'
          << "    modems: " << processo.requisicao_modem << '\n'
          << "    drives: " << processo.requisicao_disco_SATA << '\n';
}

so::EventoTick so::dispatcher::executar_tick(std::ostream* saida) {
    EventoTick evento;
    
    // cada tick reavalia admissões antes de decidir qual processo usa a CPU.
    
    evento.pids_admitidos =
        controlador_admissao_.reavaliar_espera(instante_atual_);

    Processo* despachado = escalonador_.preparar_tick(instante_atual_);
    if (despachado != nullptr) {
        evento.pid_despachado = despachado->id;
        if (saida != nullptr) {
            imprimir_despacho(*despachado, *saida);
        }
    }


    Processo* executado = escalonador_.processo_executando_atual;

    if (executado != nullptr) {
        evento.pid_executado = executado->id;
        const bool iniciou =
            processos_iniciados_.insert(executado->id).second;
        
        escalonador_.executar_unidade_cpu();

        const int ticks_consumidos =
            executado->tempo_cpu_total - executado->tempo_cpu_restante;
        
        if (saida != nullptr) {
            if (iniciou) {
                *saida << "process " << executado->id << " =>\n"
                       << "P" << executado->id << " STARTED\n";
            }
            *saida << "P" << executado->id << " instruction "
                   << ticks_consumidos << '\n';
        }

        // processa no tick a referência de memória correspondente à instrução executada.
        evento.acessos = memoria_.processar_referencias_do_tick(
            executado->id, ticks_consumidos, executado->tempo_cpu_total);

        for (const ResultadoAcessoPagina& acesso : evento.acessos) {
            if (acesso.status != StatusAcessoPagina::hit &&
                acesso.status != StatusAcessoPagina::falta) {
                throw std::runtime_error(
                    "falha ao processar referencia de pagina do PID " +
                    std::to_string(executado->id));
            }
        }

        if (executado->tempo_cpu_restante <= 0) {
            const int pid_finalizado = executado->id;
            if (!escalonador_.verificar_termino(instante_atual_)) {
                throw std::logic_error(
                    "processo terminou sem liberar a CPU");
            }

            const std::vector<int> novos_admitidos =
                controlador_admissao_.finalizar(
                    pid_finalizado, instante_atual_);
            const auto estado =
                controlador_admissao_.consultar_estado(pid_finalizado);

            if (!estado.has_value() ||
                *estado != EstadoProcessoControlado::terminado) {
                throw std::runtime_error(
                    "falha ao liberar recursos do PID " +
                    std::to_string(pid_finalizado));
            }

            evento.processo_terminou = true;
            evento.pids_admitidos.insert(
                evento.pids_admitidos.end(),
                novos_admitidos.begin(),
                novos_admitidos.end());
            if (saida != nullptr) {
                *saida << "P" << pid_finalizado << " return SIGINT\n\n";
            }
        }
    }

    ++instante_atual_;
    return evento;
}

bool so::dispatcher::existem_processos_ativos() const {
    for (const Processo& processo : processos_) {
        const auto estado =
            controlador_admissao_.consultar_estado(processo.id);
        if (estado.has_value() &&
            (*estado == EstadoProcessoControlado::aguardando ||
             *estado == EstadoProcessoControlado::pronto)) {
            return true;
        }
    }
    return false;
}

bool so::dispatcher::existe_chegada_futura() const {
    for (const Processo& processo : processos_) {
        const auto motivo =
            controlador_admissao_.consultar_motivo_espera(processo.id);
        if (motivo.has_value() &&
            *motivo == MotivoEspera::chegada_futura) {
            return true;
        }
    }
    return false;
}

void so::dispatcher::executar(std::ostream& saida) {
    // rejeições são anunciadas uma única vez, inclusive as detectadas em reavaliações posteriores
    const auto reportar_rejeicoes = [this, &saida]() {
        for (const Processo& processo : processos_) {
            const auto estado =
                controlador_admissao_.consultar_estado(processo.id);
            if (estado.has_value() &&
                *estado == EstadoProcessoControlado::rejeitado &&
                rejeicoes_reportadas_.insert(processo.id).second) {
                saida << "Processo " << processo.id
                      << " rejeitado na admissao.\n";
            }
        }
    };

    reportar_rejeicoes();
    
    while (existem_processos_ativos()) {
        // evita avançar o relógio indefinidamente se nenhum evento puder liberar a espera.
        const bool chegada_futura = existe_chegada_futura();
        if (!controlador_admissao_.ha_possibilidade_progresso(
                chegada_futura, instante_atual_)) {
            throw std::runtime_error(
                "simulacao sem progresso: processos aguardam recursos ou memoria");
        }

        executar_tick(&saida);
        reportar_rejeicoes();
    }

}

int so::dispatcher::instante_atual() const {
    return instante_atual_;
}

std::optional<so::EstadoProcessoControlado>
so::dispatcher::consultar_estado(int pid) const {
    return controlador_admissao_.consultar_estado(pid);
}

std::map<int, int> so::dispatcher::consultar_faltas_por_pid() const {
    return memoria_.consultar_faltas_por_pid();
}
