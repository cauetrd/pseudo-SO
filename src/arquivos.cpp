#include "pseudo_so/arquivos.hpp"

#include <cctype>
#include <fstream>
#include <ostream>
#include <sstream>
#include <stdexcept>

// Funções auxiliares visíveis só neste arquivo (namespace anônimo).
namespace {

// Remove espaços, tabs e '\r' (arquivos salvos no Windows) das pontas.
std::string aparar(const std::string& texto) {
    std::size_t inicio = 0;
    std::size_t fim = texto.size();
    while (inicio < fim && std::isspace(static_cast<unsigned char>(texto[inicio]))) {
        ++inicio;
    }
    while (fim > inicio && std::isspace(static_cast<unsigned char>(texto[fim - 1]))) {
        --fim;
    }
    return texto.substr(inicio, fim - inicio);
}

// "0, 0, A, 5" -> {"0", "0", "A", "5"}
std::vector<std::string> separar_por_virgula(const std::string& linha) {
    std::vector<std::string> campos;
    std::stringstream fluxo(linha);
    std::string campo;
    while (std::getline(fluxo, campo, ',')) {
        campos.push_back(aparar(campo));
    }
    return campos;
}

std::runtime_error erro_na_linha(int numero_linha, const std::string& descricao) {
    return std::runtime_error("files.txt linha " + std::to_string(numero_linha) +
                              ": " + descricao);
}

// Converte o campo inteiro em número; rejeita lixo como "3a" ou "".
int para_inteiro(const std::string& texto, int numero_linha) {
    try {
        std::size_t lidos = 0;
        int valor = std::stoi(texto, &lidos);
        if (lidos == texto.size()) {
            return valor;
        }
    } catch (const std::exception&) {
        // cai no erro abaixo
    }
    throw erro_na_linha(numero_linha, "numero invalido '" + texto + "'");
}

// Nome de arquivo é uma única letra; '0' é reservado para bloco livre.
char para_nome_arquivo(const std::string& texto, int numero_linha) {
    if (texto.size() != 1 || texto[0] == so::bloco_livre) {
        throw erro_na_linha(numero_linha, "nome de arquivo invalido '" + texto + "'");
    }
    return texto[0];
}

// Lê a próxima linha não vazia; retorna false no fim do arquivo.
bool proxima_linha(std::istream& entrada, std::string& linha, int& numero_linha) {
    while (std::getline(entrada, linha)) {
        ++numero_linha;
        linha = aparar(linha);
        if (!linha.empty()) {
            return true;
        }
    }
    return false;
}

// Linhas 1 e 2 do files.txt: um único número na linha.
int ler_inteiro_sozinho(std::istream& entrada, int& numero_linha, const char* descricao) {
    std::string linha;
    if (!proxima_linha(entrada, linha, numero_linha)) {
        throw std::runtime_error(std::string("files.txt: faltando ") + descricao);
    }
    return para_inteiro(linha, numero_linha);
}

// Linhas 3 até n+2: <nome>, <primeiro bloco>, <quantidade de blocos>
std::pair<char, so::EntradaArquivo> interpretar_segmento(const std::string& linha,
                                                         int numero_linha) {
    auto campos = separar_por_virgula(linha);
    if (campos.size() != 3) {
        throw erro_na_linha(numero_linha, "segmento deve ter <nome>, <inicio>, <blocos>");
    }
    char nome = para_nome_arquivo(campos[0], numero_linha);
    so::EntradaArquivo arquivo{para_inteiro(campos[1], numero_linha),
                               para_inteiro(campos[2], numero_linha), so::sem_dono};
    return {nome, arquivo};
}

// Linhas n+3 em diante: <pid>, <codigo>, <nome>[, <blocos se for criar>]
so::OperacaoArquivo interpretar_operacao(const std::string& linha, int numero_linha) {
    auto campos = separar_por_virgula(linha);
    if (campos.size() < 3) {
        throw erro_na_linha(numero_linha, "operacao incompleta");
    }

    so::OperacaoArquivo operacao{};
    operacao.pid = para_inteiro(campos[0], numero_linha);
    operacao.nome = para_nome_arquivo(campos[2], numero_linha);

    int codigo = para_inteiro(campos[1], numero_linha);
    if (codigo == static_cast<int>(so::CodigoOperacao::criar)) {
        if (campos.size() < 4) {
            throw erro_na_linha(numero_linha, "criacao sem quantidade de blocos");
        }
        operacao.codigo = so::CodigoOperacao::criar;
        operacao.quantidade_blocos = para_inteiro(campos[3], numero_linha);
    } else if (codigo == static_cast<int>(so::CodigoOperacao::deletar)) {
        operacao.codigo = so::CodigoOperacao::deletar;
        operacao.quantidade_blocos = 0;
    } else {
        throw erro_na_linha(numero_linha, "codigo de operacao desconhecido");
    }
    return operacao;
}

// Texto da mensagem de sucesso: "bloco 4" ou "blocos 0, 1 e 2".
std::string descrever_blocos(int primeiro_bloco, int quantidade_blocos) {
    if (quantidade_blocos == 1) {
        return "bloco " + std::to_string(primeiro_bloco);
    }
    std::string texto = "blocos ";
    for (int i = 0; i < quantidade_blocos; ++i) {
        if (i > 0) {
            texto += (i == quantidade_blocos - 1) ? " e " : ", ";
        }
        texto += std::to_string(primeiro_bloco + i);
    }
    return texto;
}

// Início comum de todas as mensagens: "O processo <pid>".
std::string prefixo(const so::OperacaoArquivo& operacao) {
    return "O processo " + std::to_string(operacao.pid);
}

// Procura o processo pelo PID; nullptr indica que ele não existe.
const so::Processo* buscar_processo(const std::vector<so::Processo>& processos, int pid) {
    for (const auto& processo : processos) {
        if (processo.id == pid) {
            return &processo;
        }
    }
    return nullptr;
}

} // namespace

namespace so {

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

    // Linha 1: quantidade de blocos do disco
    configuracao.quantidade_blocos =
        ler_inteiro_sozinho(entrada, numero_linha, "quantidade de blocos do disco");
    if (configuracao.quantidade_blocos <= 0) {
        throw std::runtime_error("files.txt: quantidade de blocos deve ser positiva");
    }

    // Linha 2: quantidade de segmentos ocupados (n)
    int quantidade_segmentos =
        ler_inteiro_sozinho(entrada, numero_linha, "quantidade de segmentos ocupados");

    // Linhas 3 até n+2: arquivos que já estão no disco
    std::string linha;
    for (int i = 0; i < quantidade_segmentos; ++i) {
        if (!proxima_linha(entrada, linha, numero_linha)) {
            throw std::runtime_error("files.txt: faltam segmentos ocupados");
        }
        auto segmento = interpretar_segmento(linha, numero_linha);
        if (!configuracao.arquivos_iniciais.insert(segmento).second) {
            throw erro_na_linha(numero_linha, "arquivo repetido");
        }
    }

    // Linha n+3 em diante: operações, até o fim do arquivo
    while (proxima_linha(entrada, linha, numero_linha)) {
        configuracao.operacoes.push_back(interpretar_operacao(linha, numero_linha));
    }
    return configuracao;
}


SistemaArquivos::SistemaArquivos(const ConfiguracaoDisco& configuracao)
    : blocos_(configuracao.quantidade_blocos, bloco_livre) {
    // Grava no disco os arquivos que já existiam antes da execução,
    // conferindo que cada um cabe no disco e não invade outro arquivo.
    for (const auto& [nome, arquivo] : configuracao.arquivos_iniciais) {
        int fim = arquivo.primeiro_bloco + arquivo.quantidade_blocos;
        if (arquivo.primeiro_bloco < 0 || arquivo.quantidade_blocos <= 0 ||
            fim > static_cast<int>(blocos_.size())) {
            throw std::runtime_error(std::string("arquivo ") + nome + " fora do disco");
        }
        for (int bloco = arquivo.primeiro_bloco; bloco < fim; ++bloco) {
            if (blocos_[bloco] != bloco_livre) {
                throw std::runtime_error(std::string("arquivo ") + nome +
                                         " sobrepoe outro arquivo");
            }
        }
        preencher(arquivo.primeiro_bloco, arquivo.quantidade_blocos, nome);
        arquivos_[nome] = arquivo;
    }
}

ResultadoOperacao SistemaArquivos::executar(const OperacaoArquivo& operacao,
                                            const Processo* processo) {
    if (processo == nullptr) {
        return {false, prefixo(operacao) + " não existe."};
    }
    if (operacao.codigo == CodigoOperacao::criar) {
        return criar(operacao, *processo);
    }
    return deletar(operacao, *processo);
}

ResultadoOperacao SistemaArquivos::criar(const OperacaoArquivo& operacao,
                                         const Processo& processo) {
    std::string nome(1, operacao.nome);

    if (operacao.quantidade_blocos <= 0) {
        return {false, prefixo(operacao) + " não pode criar o arquivo " + nome +
                           " (quantidade de blocos inválida)."};
    }
    if (arquivos_.count(operacao.nome) != 0) {
        return {false, prefixo(operacao) + " não pode criar o arquivo " + nome +
                           " (já existe um arquivo com esse nome)."};
    }

    int inicio = buscar_primeiro_espaco(operacao.quantidade_blocos);
    if (inicio < 0) {
        return {false, prefixo(operacao) + " não pode criar o arquivo " + nome +
                           " (falta de espaço)."};
    }

    // Qualquer processo (tempo real ou usuário) pode criar, se houver espaço.
    // Quem criou vira o dono, o que importa na hora de deletar.
    preencher(inicio, operacao.quantidade_blocos, operacao.nome);
    arquivos_[operacao.nome] = {inicio, operacao.quantidade_blocos, processo.id};
    return {true, prefixo(operacao) + " criou o arquivo " + nome + " (" +
                      descrever_blocos(inicio, operacao.quantidade_blocos) + ")."};
}

ResultadoOperacao SistemaArquivos::deletar(const OperacaoArquivo& operacao,
                                           const Processo& processo) {
    std::string nome(1, operacao.nome);

    auto encontrado = arquivos_.find(operacao.nome);
    if (encontrado == arquivos_.end()) {
        return {false, prefixo(operacao) + " não pode deletar o arquivo " + nome +
                           " porque ele não existe."};
    }

    // Tempo real apaga qualquer arquivo; usuário só apaga os que ele criou.
    // Arquivos que já estavam no disco têm dono sem_dono, logo só tempo real os apaga.
    const EntradaArquivo& arquivo = encontrado->second;
    if (!eh_tempo_real(processo) && arquivo.pid_dono != processo.id) {
        return {false, prefixo(operacao) + " não pode deletar o arquivo " + nome +
                           " porque não foi ele quem o criou."};
    }

    preencher(arquivo.primeiro_bloco, arquivo.quantidade_blocos, bloco_livre);
    arquivos_.erase(encontrado);
    return {true, prefixo(operacao) + " deletou o arquivo " + nome + "."};
}

// First-fit: percorre o disco a partir do bloco 0 contando blocos livres
// consecutivos e para no primeiro trecho com tamanho suficiente.
int SistemaArquivos::buscar_primeiro_espaco(int quantidade_blocos) const {
    int livres_seguidos = 0;
    for (int bloco = 0; bloco < static_cast<int>(blocos_.size()); ++bloco) {
        livres_seguidos = (blocos_[bloco] == bloco_livre) ? livres_seguidos + 1 : 0;
        if (livres_seguidos == quantidade_blocos) {
            return bloco - quantidade_blocos + 1;
        }
    }
    return -1;
}

// Grava `valor` em um intervalo contíguo: o nome do arquivo ao criar,
// ou bloco_livre ao deletar.
void SistemaArquivos::preencher(int primeiro_bloco, int quantidade_blocos, char valor) {
    for (int bloco = primeiro_bloco; bloco < primeiro_bloco + quantidade_blocos; ++bloco) {
        blocos_[bloco] = valor;
    }
}

// Relatório no formato do enunciado: uma entrada por operação, depois o mapa.
void SistemaArquivos::executar_todas(const std::vector<OperacaoArquivo>& operacoes,
                                     const std::vector<Processo>& processos,
                                     std::ostream& saida) {
    saida << "Sistema de arquivos =>\n";
    int numero = 1;
    for (const auto& operacao : operacoes) {
        ResultadoOperacao resultado =
            executar(operacao, buscar_processo(processos, operacao.pid));
        saida << "Operação " << numero++ << " => "
              << (resultado.sucesso ? "Sucesso" : "Falha") << '\n'
              << resultado.mensagem << '\n';
    }
    saida << '\n';
    imprimir_mapa(saida);
}

void SistemaArquivos::imprimir_mapa(std::ostream& saida) const {
    saida << "Mapa de ocupação do disco:\n";
    for (std::size_t bloco = 0; bloco < blocos_.size(); ++bloco) {
        saida << (bloco > 0 ? " " : "") << blocos_[bloco];
    }
    saida << '\n';
}

} // namespace so
