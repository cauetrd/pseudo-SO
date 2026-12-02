#ifndef PSEUDO_SO_DISPATCHER_HPP
#define PSEUDO_SO_DISPATCHER_HPP

#include "pseudo_so/controlador_admissao.hpp"

#include <cstddef>
#include <deque>
#include <iosfwd>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace so {

struct ResultadoCriacaoProcesso {
    int pid;
    ResultadoSolicitacao solicitacao;
};

struct EventoTick {
    std::optional<int> pid_despachado;
    std::optional<int> pid_executado;
    bool processo_terminou = false;
    std::vector<ResultadoAcessoPagina> acessos;
    std::vector<int> pids_admitidos;
};

class dispatcher {
public:
    dispatcher();

    ResultadoCriacaoProcesso criar_processo(
        int instante_chegada,
        int prioridade,
        int tempo_cpu,
        int working_set,
        const RequisicaoRecursos& requisicao,
        const std::vector<int>& referencias);

    EventoTick executar_tick(std::ostream* saida = nullptr);
    void executar(std::ostream& saida);

    int instante_atual() const;
    std::optional<EstadoProcessoControlado> consultar_estado(int pid) const;
    std::map<int, int> consultar_faltas_por_pid() const;

private:
    GerenciadorMemoria memoria_;
    GerenciadorRecursos recursos_;
    escalonador escalonador_;
    ControladorAdmissao controlador_admissao_;

    std::deque<Processo> processos_;
    std::set<int> rejeicoes_reportadas_;
    std::set<int> processos_iniciados_;
    int instante_atual_ = 0;

    bool existem_processos_ativos() const;
    bool existe_chegada_futura() const;
    void imprimir_despacho(const Processo& processo, std::ostream& saida) const;
};

} // namespace so

#endif
