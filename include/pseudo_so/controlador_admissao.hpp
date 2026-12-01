#ifndef PSEUDO_SO_CONTROLADOR_ADMISSAO_HPP
#define PSEUDO_SO_CONTROLADOR_ADMISSAO_HPP

#include "pseudo_so/escalonador.hpp"
#include "pseudo_so/gerenciador_memoria.hpp"
#include "pseudo_so/gerenciador_recursos.hpp"

#include <map>
#include <optional>
#include <vector>

namespace so {

enum class EstadoProcessoControlado {
    aguardando,
    pronto,
    terminado,
    rejeitado
};

enum class MotivoEspera {
    nenhum,
    chegada_futura,
    memoria,
    recursos,
    memoria_e_recursos
};

enum class StatusSolicitacao {
    admitido,
    aguardando,
    rejeitado,
    pid_duplicado
};

struct ResultadoSolicitacao {
    StatusSolicitacao status;
    MotivoEspera motivo;
};

class ControladorAdmissao {
public:
    ControladorAdmissao(
        GerenciadorMemoria& memoria,
        GerenciadorRecursos& recursos,
        escalonador& escalonador_processos);

    ResultadoSolicitacao solicitar(
        Processo& processo,
        int instante_chegada,
        int working_set,
        const std::vector<int>& referencias,
        const RequisicaoRecursos& requisicao,
        int instante_atual);

    std::vector<int> reavaliar_espera(int instante_atual);
    std::vector<int> finalizar(int pid, int instante_atual);

    std::vector<int> consultar_aguardando() const;
    std::optional<EstadoProcessoControlado> consultar_estado(int pid) const;
    std::optional<MotivoEspera> consultar_motivo_espera(int pid) const;
    bool ha_possibilidade_progresso(
        bool existem_eventos_futuros,
        int instante_atual) const;

private:
    struct RegistroProcesso {
        Processo* processo;
        int instante_chegada;
        int working_set;
        std::vector<int> referencias;
        RequisicaoRecursos requisicao;
        EstadoProcessoControlado estado;
        MotivoEspera motivo;
    };

    GerenciadorMemoria& memoria_;
    GerenciadorRecursos& recursos_;
    escalonador& escalonador_;
    std::map<int, RegistroProcesso> registros_;
    std::vector<int> ordem_espera_;

    static bool status_memoria_permanente(StatusMemoria status);
    static bool status_recursos_permanente(StatusRecursos status);
    MotivoEspera determinar_motivo(
        StatusMemoria memoria,
        StatusRecursos recursos) const;
    bool efetivar_admissao(
        RegistroProcesso& registro,
        int instante_atual);
};

} // namespace so

#endif
