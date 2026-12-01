#ifndef PSEUDO_SO_GERENCIADOR_MEMORIA_HPP
#define PSEUDO_SO_GERENCIADOR_MEMORIA_HPP

#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace so {

inline constexpr int quantidade_frames = 20;
inline constexpr int tamanho_frame_bytes = 1024;
inline constexpr int frames_tempo_real = 8;
inline constexpr int frames_usuario = 12;

enum class StatusMemoria {
    sucesso,
    indisponivel_temporariamente,
    dados_invalidos,
    pid_duplicado,
    pid_desconhecido,
    processo_finalizado
};

enum class StatusAcessoPagina {
    hit,
    falta,
    dados_invalidos,
    pid_desconhecido,
    processo_finalizado
};

struct ResultadoMemoria {
    StatusMemoria status;
};

struct ResultadoAcessoPagina {
    StatusAcessoPagina status;
    std::optional<int> frame;
    std::optional<int> pagina_vitima;
};

struct EstadoFrameMemoria {
    int indice;
    std::optional<int> pid;
    std::optional<int> pagina;
};

struct ResumoProcessoMemoria {
    int pid;
    int prioridade_inicial;
    int working_set;
    std::vector<int> frames_reservados;
    std::size_t referencias_processadas;
    int faltas_pagina;
    bool finalizado;
};

class GerenciadorMemoria {
public:
    GerenciadorMemoria();

    ResultadoMemoria avaliar_admissao(
        int pid,
        int prioridade_inicial,
        int working_set,
        const std::vector<int>& referencias) const;

    ResultadoMemoria admitir(
        int pid,
        int prioridade_inicial,
        int working_set,
        const std::vector<int>& referencias);

    ResultadoAcessoPagina acessar_pagina(int pid, int pagina);

    std::vector<ResultadoAcessoPagina> processar_referencias_ate(
        int pid,
        std::size_t total_referencias_processadas);

    std::vector<ResultadoAcessoPagina> processar_referencias_do_tick(
        int pid,
        int ticks_consumidos,
        int tempo_cpu_total);

    ResultadoMemoria liberar(int pid);

    // Usado somente para desfazer uma admissão conjunta que não pôde ser concluída.
    ResultadoMemoria cancelar_admissao(int pid);

    int frames_livres_tempo_real() const;
    int frames_livres_usuario() const;
    std::vector<EstadoFrameMemoria> consultar_frames() const;
    std::optional<ResumoProcessoMemoria> consultar_processo(int pid) const;
    std::map<int, int> consultar_faltas_por_pid() const;
    bool processo_ativo(int pid) const;
    bool invariantes_validas() const;

private:
    struct PaginaResidente {
        int frame;
        unsigned long long ultima_utilizacao;
    };

    struct EstadoProcesso {
        int prioridade_inicial;
        int working_set;
        std::vector<int> frames_reservados;
        std::vector<int> referencias;
        std::size_t cursor_referencias = 0;
        int faltas_pagina = 0;
        unsigned long long relogio_lru = 0;
        std::map<int, PaginaResidente> paginas_residentes;
    };

    struct FrameInterno {
        std::optional<int> pid;
        std::optional<int> pagina;
    };

    std::vector<FrameInterno> frames_;
    std::map<int, EstadoProcesso> processos_ativos_;
    std::map<int, ResumoProcessoMemoria> historico_;

    std::pair<int, int> limites_particao(int prioridade_inicial) const;
    int contar_frames_livres(int inicio, int fim) const;
    void atualizar_historico(int pid);
    void liberar_frames_do_processo(const EstadoProcesso& estado);
};

} // namespace so

#endif
