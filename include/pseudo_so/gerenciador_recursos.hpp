#ifndef PSEUDO_SO_GERENCIADOR_RECURSOS_HPP
#define PSEUDO_SO_GERENCIADOR_RECURSOS_HPP

#include <map>
#include <optional>
#include <set>

namespace so {

struct RequisicaoRecursos {
    int impressoras = 0;
    int scanners = 0;
    int modems = 0;
    int dispositivos_sata = 0;
};

inline constexpr RequisicaoRecursos inventario_total_recursos{2, 1, 1, 2};

enum class StatusRecursos {
    sucesso,
    indisponivel_temporariamente,
    dados_invalidos,
    pedido_impossivel,
    pid_duplicado,
    pid_desconhecido,
    processo_finalizado
};

struct ResultadoRecursos {
    StatusRecursos status;
};

class GerenciadorRecursos {
public:
    ResultadoRecursos avaliar_alocacao(
        int pid,
        int prioridade_inicial,
        const RequisicaoRecursos& requisicao) const;

    ResultadoRecursos alocar(
        int pid,
        int prioridade_inicial,
        const RequisicaoRecursos& requisicao);

    ResultadoRecursos liberar(int pid);

    // Usado somente no rollback da admissão conjunta.
    ResultadoRecursos cancelar_alocacao(int pid);

    RequisicaoRecursos consultar_disponiveis() const;
    std::optional<RequisicaoRecursos> consultar_alocacao(int pid) const;
    bool processo_alocado(int pid) const;
    bool invariantes_validas() const;

private:
    RequisicaoRecursos disponiveis_ = inventario_total_recursos;
    std::map<int, RequisicaoRecursos> alocacoes_;
    std::set<int> pids_finalizados_;

    static bool possui_quantidade_negativa(const RequisicaoRecursos& requisicao);
    static bool possui_algum_recurso(const RequisicaoRecursos& requisicao);
    static bool excede_inventario(const RequisicaoRecursos& requisicao);
    bool cabe_nos_disponiveis(const RequisicaoRecursos& requisicao) const;
    void devolver(const RequisicaoRecursos& requisicao);
};

} // namespace so

#endif
