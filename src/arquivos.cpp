#include "pseudo_so/arquivos.hpp"

#include <algorithm>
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

} // namespace so
