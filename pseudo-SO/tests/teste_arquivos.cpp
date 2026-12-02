// Testes do módulo de arquivos, só com a biblioteca padrão.
// Rodar com: make test_arquivos
#include "parsers/input_parser.hpp"
#include "pseudo_so/arquivos.hpp"

#include <iostream>
#include <sstream>
#include <string>

namespace {

int falhas = 0;

void verificar(bool condicao, const std::string& descricao) {
    std::cout << (condicao ? "[ok]    " : "[FALHA] ") << descricao << '\n';
    if (!condicao) {
        ++falhas;
    }
}

// Disco como texto contínuo, ex.: "XX0Y0ZZZ00".
std::string mapa(const so::SistemaArquivos& sistema) {
    return std::string(sistema.blocos().begin(), sistema.blocos().end());
}

// Para o sistema de arquivos só importam o PID e a prioridade.
so::Processo novo_processo(int pid, int prioridade) {
    return so::Processo(pid, prioridade, 1, 0, 1, false, false, false, false);
}

so::OperacaoArquivo criar(int pid, char nome, int blocos) {
    return {pid, so::CodigoOperacao::criar, nome, blocos};
}

so::OperacaoArquivo deletar(int pid, char nome) {
    return {pid, so::CodigoOperacao::deletar, nome, 0};
}

// Disco do enunciado: 10 blocos, X em 0-1, Y em 3, Z em 5-7.
so::SistemaArquivos disco_do_enunciado() {
    std::istringstream entrada("10\n3\nX, 0, 2\nY, 3, 1\nZ, 5, 3\n");
    return so::SistemaArquivos(so::parsers::ler_arquivo_operacoes(entrada));
}

void testar_leitura() {
    std::istringstream entrada(
        "10\r\n3\r\nX, 0, 2\r\nY, 3, 1\r\nZ, 5, 3\r\n"
        "0, 0, A, 5\r\n0, 1, X\r\n");
    auto configuracao = so::parsers::ler_arquivo_operacoes(entrada);

    verificar(configuracao.quantidade_blocos == 10, "le quantidade de blocos");
    verificar(configuracao.arquivos_iniciais.size() == 3, "le 3 arquivos iniciais");
    verificar(configuracao.operacoes.size() == 2, "le 2 operacoes (arquivo com CRLF)");
    verificar(configuracao.operacoes[0].quantidade_blocos == 5, "le blocos da criacao");
    verificar(configuracao.operacoes[1].codigo == so::CodigoOperacao::deletar,
              "le codigo de delecao");
}

void testar_exemplo_do_enunciado() {
    std::istringstream entrada(
        "10\n3\nX, 0, 2\nY, 3, 1\nZ, 5, 3\n"
        "0, 0, A, 5\n0, 1, X\n2, 0, B, 2\n0, 0, D, 3\n1, 0, E, 2\n");
    auto configuracao = so::parsers::ler_arquivo_operacoes(entrada);
    so::SistemaArquivos sistema(configuracao);
    std::vector<so::Processo> processos{novo_processo(0, 0), novo_processo(1, 0)};

    verificar(mapa(sistema) == "XX0Y0ZZZ00", "carga inicial do disco");

    std::ostringstream saida;
    sistema.executar_todas(configuracao.operacoes, processos, saida);
    const std::string relatorio = saida.str();

    verificar(relatorio.find("arquivo A (falta de espaço)") != std::string::npos,
              "op 1: A nao cabe");
    verificar(relatorio.find("O processo 2 não existe.") != std::string::npos,
              "op 3: processo inexistente");
    verificar(relatorio.find("arquivo D (blocos 0, 1 e 2)") != std::string::npos,
              "op 4: D ocupa blocos 0, 1 e 2");
    verificar(mapa(sistema) == "DDDY0ZZZEE", "mapa final do exemplo");
}

void testar_first_fit() {
    auto sistema = disco_do_enunciado();
    auto usuario = novo_processo(0, 1);
    // Livres: 2, 4, 8, 9.
    verificar(sistema.executar(criar(0, 'A', 1), &usuario).sucesso, "cria A (1 bloco)");
    verificar(mapa(sistema) == "XXAY0ZZZ00", "A vai para o primeiro buraco (bloco 2)");
    verificar(sistema.executar(criar(0, 'B', 2), &usuario).sucesso, "cria B (2 blocos)");
    verificar(mapa(sistema) == "XXAY0ZZZBB", "B pula o buraco de 1 bloco");
    verificar(!sistema.executar(criar(0, 'C', 2), &usuario).sucesso,
              "C falha: sobra 1 bloco, sem espaco contiguo");
}

void testar_permissoes() {
    auto sistema = disco_do_enunciado();
    auto tempo_real = novo_processo(0, 0);
    auto usuario = novo_processo(1, 2);
    auto outro_usuario = novo_processo(2, 3);

    verificar(!sistema.executar(deletar(1, 'X'), &usuario).sucesso,
              "usuario nao apaga arquivo inicial");
    verificar(sistema.executar(criar(1, 'U', 2), &usuario).sucesso, "usuario cria U");
    verificar(!sistema.executar(deletar(2, 'U'), &outro_usuario).sucesso,
              "outro usuario nao apaga U");
    verificar(sistema.executar(deletar(1, 'U'), &usuario).sucesso, "dono apaga U");
    verificar(sistema.executar(deletar(0, 'Y'), &tempo_real).sucesso,
              "tempo real apaga qualquer arquivo");
    verificar(!sistema.executar(deletar(0, 'Y'), &tempo_real).sucesso,
              "apagar arquivo inexistente falha");
}

void testar_criacao_invalida() {
    auto sistema = disco_do_enunciado();
    auto processo = novo_processo(0, 0);
    verificar(!sistema.executar(criar(0, 'Z', 1), &processo).sucesso,
              "nome repetido e rejeitado");
    verificar(!sistema.executar(criar(0, 'Q', 0), &processo).sucesso,
              "zero blocos e rejeitado");
    verificar(!sistema.executar(criar(9, 'Q', 1), nullptr).sucesso,
              "processo inexistente falha");
}

bool lanca_erro(const std::string& conteudo) {
    try {
        std::istringstream entrada(conteudo);
        so::SistemaArquivos sistema(so::parsers::ler_arquivo_operacoes(entrada));
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void testar_entrada_invalida() {
    verificar(lanca_erro("0\n0\n"), "disco sem blocos");
    verificar(lanca_erro("10\n2\nX, 0, 3\nY, 2, 1\n"), "segmentos sobrepostos");
    verificar(lanca_erro("10\n1\nX, 8, 5\n"), "segmento fora do disco");
    verificar(lanca_erro("10\n1\nX, 2147483647, 2\n"),
              "segmento extremo sem overflow");
    verificar(lanca_erro("10\n0\n0, 7, A\n"), "codigo de operacao invalido");
    verificar(lanca_erro("10\n0\n0, 0, A\n"), "criacao sem quantidade de blocos");
}

} // namespace

int main() {
    testar_leitura();
    testar_exemplo_do_enunciado();
    testar_first_fit();
    testar_permissoes();
    testar_criacao_invalida();
    testar_entrada_invalida();

    std::cout << (falhas == 0 ? "\nTodos os testes passaram.\n"
                              : "\n" + std::to_string(falhas) + " teste(s) falharam.\n");
    return falhas == 0 ? 0 : 1;
}
