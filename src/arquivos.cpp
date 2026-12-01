#include "pseudo_so/arquivos.hpp"

#include <algorithm>
#include <ostream>
#include <ostream>
#include <stdexcept>

namespace {

std::size_t validar_quantidade_blocos(int quantidade_blocos) {
    if (quantidade_blocos <= 0) {
        throw std::invalid_argument(
            "quantidade de blocos do disco deve ser positiva");
    }
    return static_cast<std::size_t>(quantidade_blocos);
}

} // namespace

namespace so {

SistemaArquivos::SistemaArquivos(const ConfiguracaoDisco& configuracao)
    : blocos_(validar_quantidade_blocos(configuracao.quantidade_blocos),
              bloco_livre),
      arquivos_(configuracao.arquivos_iniciais) {
    for (auto& entrada : arquivos_) {
        const char nome = entrada.first;
        EntradaArquivo& arquivo = entrada.second;
        if (nome == bloco_livre || arquivo.primeiro_bloco < 0 ||
            arquivo.quantidade_blocos <= 0) {
            throw std::invalid_argument("segmento inicial de arquivo invalido");
        }

        const std::size_t inicio =
            static_cast<std::size_t>(arquivo.primeiro_bloco);
        const std::size_t quantidade =
            static_cast<std::size_t>(arquivo.quantidade_blocos);
        if (inicio > blocos_.size() ||
            quantidade > blocos_.size() - inicio) {
            throw std::invalid_argument(
                "segmento inicial de arquivo excede o disco");
        }

        for (std::size_t i = inicio; i < inicio + quantidade; ++i) {
            if (blocos_[i] != bloco_livre) {
                throw std::invalid_argument(
                    "segmentos iniciais de arquivos se sobrepoem");
            }
            blocos_[i] = nome;
        }
        arquivo.pid_dono = sem_dono;
    }
}

ResultadoOperacao SistemaArquivos::executar(
    const OperacaoArquivo& operacao,
    const Processo* processo) {
    if (processo == nullptr || processo->id != operacao.pid) {
        return {false, "PID inexistente"};
    }
    if (operacao.nome == bloco_livre) {
        return {false, "nome de arquivo invalido"};
    }

    switch (operacao.codigo) {
    case CodigoOperacao::criar:
        return criar(operacao, *processo);
    case CodigoOperacao::deletar:
        return deletar(operacao, *processo);
    }
    return {false, "codigo de operacao invalido"};
}

void SistemaArquivos::executar_todas(
    const std::vector<OperacaoArquivo>& operacoes,
    const std::vector<Processo>& processos,
    std::ostream& saida) {
    saida << "Sistema de arquivos =>\n";
    for (const OperacaoArquivo& operacao : operacoes) {
        const auto processo = std::find_if(
            processos.begin(),
            processos.end(),
            [&operacao](const Processo& candidato) {
                return candidato.id == operacao.pid;
            });
        const Processo* processo_ptr =
            processo == processos.end() ? nullptr : &*processo;
        const ResultadoOperacao resultado = executar(operacao, processo_ptr);

        saida << "PID " << operacao.pid << ": "
              << (operacao.codigo == CodigoOperacao::criar ? "criar " : "deletar ")
              << operacao.nome << " - "
              << (resultado.sucesso ? "sucesso: " : "falha: ")
              << resultado.mensagem << '\n';
    }
}

void SistemaArquivos::imprimir_mapa(std::ostream& saida) const {
    saida << "Mapa final do disco:\n";
    for (std::size_t i = 0; i < blocos_.size(); ++i) {
        saida << i << ": " << blocos_[i] << '\n';
    }
}

ResultadoOperacao SistemaArquivos::criar(
    const OperacaoArquivo& operacao,
    const Processo& processo) {
    if (operacao.quantidade_blocos <= 0) {
        return {false, "quantidade de blocos deve ser positiva"};
    }
    if (arquivos_.find(operacao.nome) != arquivos_.end()) {
        return {false, "arquivo ja existe"};
    }

    const int inicio = buscar_primeiro_espaco(operacao.quantidade_blocos);
    if (inicio < 0) {
        return {false, "nao ha espaco contiguo suficiente"};
    }

    const auto insercao = arquivos_.emplace(
        operacao.nome,
        EntradaArquivo{inicio, operacao.quantidade_blocos, processo.id});
    if (!insercao.second) {
        return {false, "arquivo ja existe"};
    }
    preencher(inicio, operacao.quantidade_blocos, operacao.nome);
    return {true, "arquivo criado"};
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

ResultadoOperacao SistemaArquivos::deletar(
    const OperacaoArquivo& operacao,
    const Processo& processo) {
    const auto arquivo = arquivos_.find(operacao.nome);
    if (arquivo == arquivos_.end()) {
        return {false, "arquivo nao existe"};
    }
    if (!eh_tempo_real(processo) &&
        arquivo->second.pid_dono != processo.id) {
        return {false, "permissao negada"};
    }

    preencher(
        arquivo->second.primeiro_bloco,
        arquivo->second.quantidade_blocos,
        bloco_livre);
    arquivos_.erase(arquivo);
    return {true, "arquivo removido"};
}

int SistemaArquivos::buscar_primeiro_espaco(int quantidade_blocos) const {
    if (quantidade_blocos <= 0 ||
        static_cast<std::size_t>(quantidade_blocos) > blocos_.size()) {
        return -1;
    }

    int livres_consecutivos = 0;
    for (std::size_t i = 0; i < blocos_.size(); ++i) {
        if (blocos_[i] == bloco_livre) {
            ++livres_consecutivos;
            if (livres_consecutivos == quantidade_blocos) {
                return static_cast<int>(i + 1 - quantidade_blocos);
            }
        } else {
            livres_consecutivos = 0;
        }
    }
    return -1;
}

void SistemaArquivos::preencher(
    int primeiro_bloco,
    int quantidade_blocos,
    char valor) {
    for (int i = 0; i < quantidade_blocos; ++i) {
        blocos_[static_cast<std::size_t>(primeiro_bloco + i)] = valor;
    }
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
