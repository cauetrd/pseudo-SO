#include "parsers/input_parser.hpp"

#include <charconv>
#include <cctype>
#include <fstream>
#include <string_view>
#include <utility>

namespace so::parsers {
namespace {

std::string_view remover_espacos(std::string_view texto) {
    while (!texto.empty() &&
           std::isspace(static_cast<unsigned char>(texto.front()))) {
        texto.remove_prefix(1);
    }
    while (!texto.empty() &&
           std::isspace(static_cast<unsigned char>(texto.back()))) {
        texto.remove_suffix(1);
    }
    return texto;
}

bool converter_inteiro(std::string_view texto, int& valor) {
    texto = remover_espacos(texto);
    if (texto.empty()) {
        return false;
    }
    const char* inicio = texto.data();
    const char* fim = inicio + texto.size();
    const auto conversao = std::from_chars(inicio, fim, valor);
    return conversao.ec == std::errc{} && conversao.ptr == fim;
}

bool separar_inteiros(
    const std::string& linha,
    bool permitir_linha_vazia,
    std::vector<int>& valores) {
    if (remover_espacos(linha).empty()) {
        return permitir_linha_vazia;
    }

    std::size_t inicio = 0;
    while (inicio <= linha.size()) {
        const std::size_t virgula = linha.find(',', inicio);
        const std::size_t fim =
            virgula == std::string::npos ? linha.size() : virgula;
        int valor = 0;
        if (!converter_inteiro(
                std::string_view(linha).substr(inicio, fim - inicio), valor)) {
            return false;
        }
        valores.push_back(valor);
        if (virgula == std::string::npos) {
            break;
        }
        inicio = virgula + 1;
    }
    return true;
}

bool recursos_validos(
    int prioridade,
    const RequisicaoRecursos& recursos) {
    if (recursos.impressoras < 0 || recursos.scanners < 0 ||
        recursos.modems < 0 || recursos.dispositivos_sata < 0 ||
        recursos.impressoras > inventario_total_recursos.impressoras ||
        recursos.scanners > inventario_total_recursos.scanners ||
        recursos.modems > inventario_total_recursos.modems ||
        recursos.dispositivos_sata >
            inventario_total_recursos.dispositivos_sata) {
        return false;
    }
    return prioridade != 0 ||
           (recursos.impressoras == 0 && recursos.scanners == 0 &&
            recursos.modems == 0 && recursos.dispositivos_sata == 0);
}

} // namespace

ResultadoLeituraProcessos ler_arquivo_processos(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) {
        return {false, "nao foi possivel abrir o arquivo de processos", {}};
    }

    std::vector<DadosProcessoEntrada> processos;
    std::string linha;
    int numero_linha = 0;
    while (std::getline(arquivo, linha)) {
        ++numero_linha;
        if (processos.size() >= 1000) {
            return {false, "limite de 1000 processos excedido", {}};
        }
        std::vector<int> campos;
        if (!separar_inteiros(linha, false, campos) || campos.size() != 8) {
            return {false,
                    "linha " + std::to_string(numero_linha) +
                        " deve conter exatamente 8 inteiros",
                    {}};
        }

        const int prioridade = campos[1];
        const int capacidade = prioridade == 0 ? 8 : 12;
        const RequisicaoRecursos recursos{
            campos[4], campos[5], campos[6], campos[7]};
        if (campos[0] < 0 || prioridade < 0 || prioridade > 3 ||
            campos[2] <= 0 || campos[3] <= 0 ||
            !recursos_validos(prioridade, recursos)) {
            return {false,
                    "valores invalidos na linha " +
                        std::to_string(numero_linha),
                    {}};
        }

        processos.push_back(DadosProcessoEntrada{
            static_cast<int>(processos.size()),
            campos[0],
            prioridade,
            campos[2],
            campos[3],
            campos[3] <= capacidade,
            recursos});
    }

    if (arquivo.bad()) {
        return {false, "erro durante a leitura do arquivo de processos", {}};
    }
    return {true, "", std::move(processos)};
}

ResultadoLeituraStrings ler_arquivo_strings(
    const std::string& caminho,
    std::size_t quantidade_processos) {
    std::ifstream arquivo(caminho);
    if (!arquivo) {
        return {false, "nao foi possivel abrir o arquivo de strings", {}};
    }

    std::vector<std::vector<int>> referencias;
    std::string linha;
    std::size_t numero_linha = 0;
    while (std::getline(arquivo, linha)) {
        ++numero_linha;
        std::vector<int> paginas;
        if (!separar_inteiros(linha, true, paginas)) {
            return {false,
                    "referencia invalida na linha " +
                        std::to_string(numero_linha),
                    {}};
        }
        for (int pagina : paginas) {
            if (pagina < 0) {
                return {false,
                        "pagina negativa na linha " +
                            std::to_string(numero_linha),
                        {}};
            }
        }
        referencias.push_back(std::move(paginas));
    }

    if (arquivo.bad()) {
        return {false, "erro durante a leitura do arquivo de strings", {}};
    }
    if (referencias.size() != quantidade_processos) {
        return {false,
                "a quantidade de linhas de strings difere da quantidade de processos",
                {}};
    }
    return {true, "", std::move(referencias)};
}

} // namespace so::parsers
