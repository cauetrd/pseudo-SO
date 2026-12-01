#ifndef PSEUDO_SO_ARQUIVOS_HPP
#define PSEUDO_SO_ARQUIVOS_HPP

#include "pseudo_so/processo.hpp"

#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace so {

// Valor gravado num bloco livre do disco (o mapa mostra '0' para blocos vazios).
inline constexpr char bloco_livre = '0';

// Dono de arquivos que já estavam no disco antes da execução (nenhum processo).
inline constexpr int sem_dono = -1;

enum class CodigoOperacao { criar = 0, deletar = 1 };

// Uma linha de operação do files.txt: <pid>, <codigo>, <nome>[, <blocos>]
struct OperacaoArquivo {
    int pid;
    CodigoOperacao codigo;
    char nome;
    int quantidade_blocos; // só usado em criar
};

// Arquivo gravado no disco: alocação contígua, logo basta início + tamanho.
struct EntradaArquivo {
    int primeiro_bloco;
    int quantidade_blocos;
    int pid_dono;
};

struct ResultadoOperacao {
    bool sucesso;
    std::string mensagem;
};

// Conteúdo completo do files.txt já interpretado.
struct ConfiguracaoDisco {
    int quantidade_blocos = 0;
    std::map<char, EntradaArquivo> arquivos_iniciais;
    std::vector<OperacaoArquivo> operacoes;
};

// Lê o segundo arquivo de entrada (files.txt). Lança std::runtime_error se o
// arquivo estiver mal formatado ou se os segmentos iniciais forem inválidos.
ConfiguracaoDisco ler_arquivo_operacoes(const std::string& caminho);
ConfiguracaoDisco ler_arquivo_operacoes(std::istream& entrada);

class SistemaArquivos {
public:
    explicit SistemaArquivos(const ConfiguracaoDisco& configuracao);

    // Executa uma operação. `processo` é nullptr quando o PID não existe.
    ResultadoOperacao executar(const OperacaoArquivo& operacao,
                               const Processo* processo);

    // Executa todas as operações em ordem, procurando cada PID em `processos`,
    // e imprime o relatório no formato do enunciado.
    void executar_todas(const std::vector<OperacaoArquivo>& operacoes,
                        const std::vector<Processo>& processos,
                        std::ostream& saida);

    void imprimir_mapa(std::ostream& saida) const;

    const std::vector<char>& blocos() const { return blocos_; }

private:
    ResultadoOperacao criar(const OperacaoArquivo& operacao, const Processo& processo);
    ResultadoOperacao deletar(const OperacaoArquivo& operacao, const Processo& processo);

    // First-fit a partir do bloco 0. Retorna -1 se não houver espaço contíguo.
    int buscar_primeiro_espaco(int quantidade_blocos) const;
    void preencher(int primeiro_bloco, int quantidade_blocos, char valor);

    std::vector<char> blocos_;               // um caractere por bloco do disco
    std::map<char, EntradaArquivo> arquivos_; // tabela de arquivos (nome -> local)
};

// Processos de tempo real têm prioridade 0.
inline bool eh_tempo_real(const Processo& processo) {
    return processo.prioridade_inicial == 0;
}

} // namespace so

#endif
