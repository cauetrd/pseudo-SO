#include "parsers/input_parser.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string aparar(const std::string& texto) {
    std::size_t inicio = 0;
    std::size_t fim = texto.size();
    while (inicio < fim &&
           std::isspace(static_cast<unsigned char>(texto[inicio]))) {
        ++inicio;
    }
    while (fim > inicio &&
           std::isspace(static_cast<unsigned char>(texto[fim - 1]))) {
        --fim;
    }
    return texto.substr(inicio, fim - inicio);
}

std::vector<std::string> separar_por_virgula(const std::string& linha) {
    std::vector<std::string> campos;
    std::stringstream fluxo(linha);
    std::string campo;
    while (std::getline(fluxo, campo, ',')) {
        campos.push_back(aparar(campo));
    }
    return campos;
}

std::runtime_error erro_na_linha(
    int numero_linha,
    const std::string& descricao) {
    return std::runtime_error(
        "files.txt linha " + std::to_string(numero_linha) + ": " + descricao);
}

int para_inteiro(const std::string& texto, int numero_linha) {
    try {
        std::size_t lidos = 0;
        const int valor = std::stoi(texto, &lidos);
        if (lidos == texto.size()) {
            return valor;
        }
    } catch (const std::exception&) {
    }
    throw erro_na_linha(numero_linha, "numero invalido '" + texto + "'");
}

char para_nome_arquivo(const std::string& texto, int numero_linha) {
    if (texto.size() != 1 || texto[0] == so::bloco_livre ||
        !std::isalpha(static_cast<unsigned char>(texto[0]))) {
        throw erro_na_linha(
            numero_linha, "nome de arquivo invalido '" + texto + "'");
    }
    return texto[0];
}

bool proxima_linha(
    std::istream& entrada,
    std::string& linha,
    int& numero_linha) {
    while (std::getline(entrada, linha)) {
        ++numero_linha;
        linha = aparar(linha);
        if (!linha.empty()) {
            return true;
        }
    }
    return false;
}

int ler_inteiro_sozinho(
    std::istream& entrada,
    int& numero_linha,
    const char* descricao) {
    std::string linha;
    if (!proxima_linha(entrada, linha, numero_linha)) {
        throw std::runtime_error(std::string("files.txt: faltando ") + descricao);
    }
    return para_inteiro(linha, numero_linha);
}

std::pair<char, so::EntradaArquivo> interpretar_segmento(
    const std::string& linha,
    int numero_linha) {
    const auto campos = separar_por_virgula(linha);
    if (campos.size() != 3) {
        throw erro_na_linha(
            numero_linha, "segmento deve ter <nome>, <inicio>, <blocos>");
    }
    const char nome = para_nome_arquivo(campos[0], numero_linha);
    const so::EntradaArquivo arquivo{
        para_inteiro(campos[1], numero_linha),
        para_inteiro(campos[2], numero_linha),
        so::sem_dono};
    return {nome, arquivo};
}

so::OperacaoArquivo interpretar_operacao(
    const std::string& linha,
    int numero_linha) {
    const auto campos = separar_por_virgula(linha);
    if (campos.size() < 3) {
        throw erro_na_linha(numero_linha, "operacao incompleta");
    }

    so::OperacaoArquivo operacao{};
    operacao.pid = para_inteiro(campos[0], numero_linha);
    operacao.nome = para_nome_arquivo(campos[2], numero_linha);
    const int codigo = para_inteiro(campos[1], numero_linha);

    if (codigo == static_cast<int>(so::CodigoOperacao::criar)) {
        if (campos.size() != 4) {
            throw erro_na_linha(
                numero_linha,
                "criacao deve ter <pid>, 0, <nome>, <blocos>");
        }
        operacao.codigo = so::CodigoOperacao::criar;
        operacao.quantidade_blocos = para_inteiro(campos[3], numero_linha);
    } else if (codigo == static_cast<int>(so::CodigoOperacao::deletar)) {
        if (campos.size() != 3) {
            throw erro_na_linha(
                numero_linha, "exclusao deve ter <pid>, 1, <nome>");
        }
        operacao.codigo = so::CodigoOperacao::deletar;
        operacao.quantidade_blocos = 0;
    } else {
        throw erro_na_linha(numero_linha, "codigo de operacao desconhecido");
    }
    return operacao;
}

} // namespace

namespace so::parsers {

ConfiguracaoDisco ler_arquivo_operacoes(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) {
        throw std::runtime_error("nao foi possivel abrir " + caminho);
    }
    return ler_arquivo_operacoes(arquivo);
}

ConfiguracaoDisco ler_arquivo_operacoes(std::istream& entrada) {
    ConfiguracaoDisco configuracao;
    int numero_linha = 0;
    configuracao.quantidade_blocos =
        ler_inteiro_sozinho(entrada, numero_linha, "quantidade de blocos do disco");
    if (configuracao.quantidade_blocos <= 0) {
        throw std::runtime_error(
            "files.txt: quantidade de blocos deve ser positiva");
    }

    const int quantidade_segmentos =
        ler_inteiro_sozinho(entrada, numero_linha, "quantidade de segmentos ocupados");
    if (quantidade_segmentos < 0) {
        throw std::runtime_error(
            "files.txt: quantidade de segmentos nao pode ser negativa");
    }

    std::string linha;
    for (int i = 0; i < quantidade_segmentos; ++i) {
        if (!proxima_linha(entrada, linha, numero_linha)) {
            throw std::runtime_error("files.txt: faltam segmentos ocupados");
        }
        const auto segmento = interpretar_segmento(linha, numero_linha);
        if (!configuracao.arquivos_iniciais.insert(segmento).second) {
            throw erro_na_linha(numero_linha, "arquivo repetido");
        }
    }

    while (proxima_linha(entrada, linha, numero_linha)) {
        configuracao.operacoes.push_back(
            interpretar_operacao(linha, numero_linha));
    }
    if (entrada.bad()) {
        throw std::runtime_error("files.txt: erro durante a leitura");
    }
    return configuracao;
}

} // namespace so::parsers
