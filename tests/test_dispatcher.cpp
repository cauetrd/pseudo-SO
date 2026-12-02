// Testes de integracao do despachante e dos modulos de apoio.
#include "parsers/input_parser.hpp"
#include "pseudo_so/controlador_admissao.hpp"
#include "pseudo_so/dispatcher.hpp"
#include "pseudo_so/escalonador.hpp"
#include "pseudo_so/gerenciador_memoria.hpp"
#include "pseudo_so/gerenciador_recursos.hpp"

#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

int testes = 0;
int falhas = 0;

void verificar(bool condicao, const std::string& descricao) {
    ++testes;
    std::cout << (condicao ? "[ok]    " : "[FALHA] ")
              << descricao << '\n';
    if (!condicao) {
        ++falhas;
    }
}

so::RequisicaoRecursos sem_recursos() {
    return {};
}

bool estado_igual(const so::dispatcher& despachante,
                  int pid,
                  so::EstadoProcessoControlado esperado) {
    const auto estado = despachante.consultar_estado(pid);
    return estado.has_value() && *estado == esperado;
}

void testar_exemplo_oficial() {
    const std::vector<int> referencias_p0{
        1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    const std::vector<int> referencias_p1{
        7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 1, 0,
        2, 8, 9, 10, 11, 12, 9, 7, 8, 3, 0, 1, 15};

    so::dispatcher despachante;
    const auto p0 = despachante.criar_processo(
        2, 0, 3, 4, sem_recursos(), referencias_p0);
    const auto p1 = despachante.criar_processo(
        8, 0, 2, 8, sem_recursos(), referencias_p1);

    verificar(p0.pid == 0 && p1.pid == 1,
              "PIDs sequenciais iniciados em zero");
    verificar(p0.solicitacao.motivo == so::MotivoEspera::chegada_futura &&
                  p1.solicitacao.motivo == so::MotivoEspera::chegada_futura,
              "processos aguardam o respectivo instante de chegada");

    std::ostringstream saida;
    despachante.executar(saida);
    const std::map<int, int> faltas =
        despachante.consultar_faltas_por_pid();

    verificar(faltas.at(0) == 7,
              "exemplo oficial: P0 tem exatamente 7 faltas de pagina");
    verificar(faltas.at(1) == 15,
              "exemplo oficial: P1 tem exatamente 15 faltas de pagina");
    verificar(despachante.instante_atual() == 10,
              "faltas de pagina nao acrescentam tempo de CPU");
    verificar(estado_igual(
                  despachante, 0, so::EstadoProcessoControlado::terminado) &&
                  estado_igual(
                      despachante, 1,
                      so::EstadoProcessoControlado::terminado),
              "todos os processos validos do exemplo terminam");
    verificar(saida.str().find("P0 STARTED") != std::string::npos &&
                  saida.str().find("P1 return SIGINT") != std::string::npos,
              "despachante exibe inicio, instrucoes e termino");
}

void testar_feedback_e_tempo_real() {
    so::dispatcher despachante;
    despachante.criar_processo(0, 1, 3, 1, sem_recursos(), {}); // P0
    despachante.criar_processo(0, 2, 1, 1, sem_recursos(), {}); // P1
    despachante.criar_processo(1, 0, 2, 1, sem_recursos(), {}); // P2
    despachante.criar_processo(2, 0, 1, 1, sem_recursos(), {}); // P3

    std::vector<int> ordem;
    for (int i = 0; i < 7; ++i) {
        const so::EventoTick evento = despachante.executar_tick();
        if (evento.pid_executado.has_value()) {
            ordem.push_back(*evento.pid_executado);
        }
    }

    const std::vector<int> esperada{0, 2, 2, 3, 1, 0, 0};
    verificar(ordem == esperada,
              "feedback, preempcao de usuario e FIFO de tempo real");
    verificar(estado_igual(
                  despachante, 0, so::EstadoProcessoControlado::terminado) &&
                  estado_igual(
                      despachante, 1,
                      so::EstadoProcessoControlado::terminado) &&
                  estado_igual(
                      despachante, 2,
                      so::EstadoProcessoControlado::terminado) &&
                  estado_igual(
                      despachante, 3,
                      so::EstadoProcessoControlado::terminado),
              "processos terminam depois das preempcoes");
}

void testar_aging() {
    so::escalonador escalonador;
    so::Processo tempo_real(0, 0, 6, 0, 1, false, false, false, false);
    so::Processo usuario(1, 3, 1, 0, 1, false, false, false, false);
    verificar(escalonador.adicionar(tempo_real, 0) &&
                  escalonador.adicionar(usuario, 0),
              "escalonador aceita processos nas filas validas");

    for (int instante = 0; instante < 6; ++instante) {
        escalonador.preparar_tick(instante);
        escalonador.executar_unidade_cpu();
    }
    verificar(usuario.prioridade_atual == 2,
              "aging promove processo que espera cinco milissegundos");
    verificar(escalonador.preparar_tick(6) == &usuario,
              "processo promovido e despachado apos o tempo real");
}

void testar_limite_das_filas() {
    std::vector<so::Processo> processos;
    processos.reserve(1001);
    for (int pid = 0; pid <= 1000; ++pid) {
        processos.emplace_back(
            pid, 1, 1, 0, 1, false, false, false, false);
    }

    so::Filas filas;
    bool primeiros_aceitos = true;
    for (int pid = 0; pid < 1000; ++pid) {
        primeiros_aceitos =
            filas.enfileirar(processos[pid], 0) && primeiros_aceitos;
    }
    verificar(primeiros_aceitos,
              "fila aceita ate o limite de 1000 processos");
    verificar(!filas.enfileirar(processos[1000], 0),
              "fila rejeita processo acima do limite");
}

void testar_memoria_particoes_e_reutilizacao() {
    so::GerenciadorMemoria memoria;
    verificar(memoria.admitir(0, 0, 8, {1}).status ==
                  so::StatusMemoria::sucesso &&
                  memoria.admitir(1, 1, 12, {2}).status ==
                  so::StatusMemoria::sucesso,
              "particoes admitem 8 frames de tempo real e 12 de usuario");
    verificar(memoria.frames_livres_tempo_real() == 0 &&
                  memoria.frames_livres_usuario() == 0,
              "disputa por frames respeita as duas particoes");
    verificar(memoria.avaliar_admissao(2, 0, 1, {}).status ==
                  so::StatusMemoria::indisponivel_temporariamente &&
                  memoria.avaliar_admissao(3, 1, 1, {}).status ==
                  so::StatusMemoria::indisponivel_temporariamente,
              "processos bloqueiam quando sua particao esta cheia");
    verificar(memoria.invariantes_validas(),
              "isolamento das particoes mantem as invariantes");

    memoria.liberar(0);
    memoria.liberar(1);
    verificar(memoria.admitir(2, 0, 8, {3}).status ==
                  so::StatusMemoria::sucesso &&
                  memoria.admitir(3, 2, 12, {4}).status ==
                  so::StatusMemoria::sucesso,
              "frames liberados podem ser reutilizados");
}

void testar_lru_local_e_isolamento() {
    so::GerenciadorMemoria memoria;
    memoria.admitir(0, 1, 2, {1});
    memoria.admitir(1, 1, 2, {9});

    const auto primeira_falta = memoria.acessar_pagina(0, 2);
    const auto hit = memoria.acessar_pagina(0, 1);
    const auto substituicao = memoria.acessar_pagina(0, 3);

    verificar(primeira_falta.status == so::StatusAcessoPagina::falta &&
                  hit.status == so::StatusAcessoPagina::hit,
              "pre-carga evita falta na primeira pagina");
    verificar(substituicao.pagina_vitima == std::optional<int>(2),
              "LRU local substitui a pagina menos recentemente usada");

    bool pagina_do_outro_processo_preservada = false;
    for (const auto& frame : memoria.consultar_frames()) {
        if (frame.pid == std::optional<int>(1) &&
            frame.pagina == std::optional<int>(9)) {
            pagina_do_outro_processo_preservada = true;
        }
    }
    verificar(pagina_do_outro_processo_preservada,
              "substituicao local nao altera paginas de outro processo");
    verificar(memoria.consultar_faltas_por_pid().at(0) == 2 &&
                  memoria.consultar_faltas_por_pid().at(1) == 0,
              "faltas de pagina sao contabilizadas individualmente");
}

void testar_processamento_integral_referencias() {
    const std::vector<int> referencias_p0{
        1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    const std::vector<int> referencias_p1{
        7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 1, 0,
        2, 8, 9, 10, 11, 12, 9, 7, 8, 3, 0, 1, 15};
    so::GerenciadorMemoria memoria;

    memoria.admitir(0, 0, 4, referencias_p0);
    memoria.processar_referencias_ate(0, referencias_p0.size());
    const auto resumo_p0 = memoria.consultar_processo(0);
    verificar(resumo_p0.has_value() &&
                  resumo_p0->referencias_processadas == referencias_p0.size() &&
                  resumo_p0->faltas_pagina == 7,
              "string completa de P0 e processada");
    memoria.liberar(0);

    memoria.admitir(1, 0, 8, referencias_p1);
    memoria.processar_referencias_ate(1, referencias_p1.size());
    const auto resumo_p1 = memoria.consultar_processo(1);
    verificar(resumo_p1.has_value() &&
                  resumo_p1->referencias_processadas == referencias_p1.size() &&
                  resumo_p1->faltas_pagina == 15,
              "string completa de P1 e processada");
}

void testar_recursos() {
    so::GerenciadorRecursos recursos;
    const so::RequisicaoRecursos scanner{0, 1, 0, 0};
    const so::RequisicaoRecursos invalida{3, 0, 0, 0};

    verificar(recursos.alocar(0, 1, scanner).status ==
                  so::StatusRecursos::sucesso,
              "processo de usuario adquire dispositivo com exclusividade");
    verificar(recursos.alocar(1, 1, scanner).status ==
                  so::StatusRecursos::indisponivel_temporariamente,
              "disputa por dispositivo bloqueia o segundo processo");
    verificar(recursos.consultar_disponiveis().impressoras == 2 &&
                  recursos.consultar_disponiveis().scanners == 0,
              "falha de aquisicao nao aloca recursos parcialmente");
    verificar(recursos.avaliar_alocacao(2, 0, scanner).status ==
                  so::StatusRecursos::pedido_impossivel,
              "processo de tempo real nao pode solicitar E/S");
    verificar(recursos.avaliar_alocacao(2, 1, invalida).status ==
                  so::StatusRecursos::pedido_impossivel,
              "pedido acima do inventario e rejeitado");
    recursos.liberar(0);
    verificar(recursos.alocar(1, 1, scanner).status ==
                  so::StatusRecursos::sucesso &&
                  recursos.invariantes_validas(),
              "dispositivo liberado e reutilizado integralmente");
}

void testar_admissao_conjunta() {
    so::GerenciadorMemoria memoria;
    so::GerenciadorRecursos recursos;
    so::escalonador escalonador;
    so::ControladorAdmissao controlador(memoria, recursos, escalonador);
    so::Processo p0(0, 1, 1, 0, 12, false, true, false, false);
    so::Processo p1(1, 1, 1, 0, 12, false, true, false, false);
    const so::RequisicaoRecursos scanner{0, 1, 0, 0};

    const auto resultado_p0 =
        controlador.solicitar(p0, 0, 12, {}, scanner, 0);
    const auto resultado_p1 =
        controlador.solicitar(p1, 0, 12, {}, scanner, 0);
    verificar(resultado_p0.status == so::StatusSolicitacao::admitido &&
                  resultado_p1.status == so::StatusSolicitacao::aguardando &&
                  resultado_p1.motivo == so::MotivoEspera::memoria_e_recursos,
              "memoria e E/S sao verificadas em conjunto na admissao");

    verificar(escalonador.preparar_tick(0) == &p0,
              "primeiro processo admitido recebe a CPU");
    escalonador.executar_unidade_cpu();
    escalonador.verificar_termino(1);
    const std::vector<int> desbloqueados = controlador.finalizar(0, 1);
    verificar(desbloqueados == std::vector<int>{1} &&
                  controlador.consultar_estado(1) ==
                      std::optional<so::EstadoProcessoControlado>(
                          so::EstadoProcessoControlado::pronto),
              "termino libera memoria e E/S e desbloqueia processo");

    escalonador.preparar_tick(1);
    escalonador.executar_unidade_cpu();
    escalonador.verificar_termino(2);
    controlador.finalizar(1, 2);
    const auto disponiveis = recursos.consultar_disponiveis();
    verificar(memoria.frames_livres_usuario() == so::frames_usuario &&
                  disponiveis.impressoras == 2 &&
                  disponiveis.scanners == 1 &&
                  disponiveis.modems == 1 &&
                  disponiveis.dispositivos_sata == 2,
              "termino final devolve todos os recursos");
}

void testar_parsers_e_entradas_invalidas() {
    const auto processos =
        so::parsers::ler_arquivo_processos("input_files/processes.txt");
    const auto strings = so::parsers::ler_arquivo_strings(
        "input_files/string.txt", processos.processos.size());
    verificar(processos.sucesso && !processos.processos.empty(),
              "arquivo de processos do exemplo e lido");
    verificar(strings.sucesso &&
                  strings.referencias_por_pid.size() ==
                      processos.processos.size(),
              "arquivo de strings do exemplo e lido");

    const std::string caminho_processos = "build/processos_invalidos.txt";
    {
        std::ofstream arquivo(caminho_processos);
        arquivo << "0, 4, 1, 1, 0, 0, 0, 0\n";
    }
    const auto processos_invalidos =
        so::parsers::ler_arquivo_processos(caminho_processos);
    std::remove(caminho_processos.c_str());
    verificar(!processos_invalidos.sucesso,
              "prioridade invalida no arquivo de processos e rejeitada");

    const std::string caminho_strings = "build/strings_invalidas.txt";
    {
        std::ofstream arquivo(caminho_strings);
        arquivo << "1, -2, 3\n";
    }
    const auto strings_invalidas =
        so::parsers::ler_arquivo_strings(caminho_strings, 1);
    std::remove(caminho_strings.c_str());
    verificar(!strings_invalidas.sucesso,
              "pagina negativa no arquivo de strings e rejeitada");
    verificar(!so::parsers::ler_arquivo_processos(
                   "build/arquivo_inexistente.txt").sucesso,
              "arquivo de entrada inexistente gera erro controlado");

    const std::string caminho_processos_grandes =
        "build/processos_working_set_grande.txt";
    {
        std::ofstream arquivo(caminho_processos_grandes);
        arquivo << "0, 1, 1, 13, 0, 0, 0, 0\n"
                << "0, 1, 1, 1, 0, 0, 0, 0\n";
    }
    const auto processos_grandes =
        so::parsers::ler_arquivo_processos(caminho_processos_grandes);
    std::remove(caminho_processos_grandes.c_str());
    verificar(processos_grandes.sucesso &&
                  processos_grandes.processos.size() == 2 &&
                  processos_grandes.processos[0].pid == 0 &&
                  !processos_grandes.processos[0].working_set_valido &&
                  processos_grandes.processos[1].pid == 1 &&
                  processos_grandes.processos[1].working_set_valido,
              "working set acima do limite e ignorado sem renumerar PIDs");

    if (processos_grandes.sucesso) {
        so::dispatcher despachante;
        const auto ignorado = despachante.criar_processo(
            processos_grandes.processos[0].instante_inicializacao,
            processos_grandes.processos[0].prioridade,
            processos_grandes.processos[0].tempo_cpu,
            processos_grandes.processos[0].working_set,
            processos_grandes.processos[0].recursos,
            {});
        const auto valido = despachante.criar_processo(
            processos_grandes.processos[1].instante_inicializacao,
            processos_grandes.processos[1].prioridade,
            processos_grandes.processos[1].tempo_cpu,
            processos_grandes.processos[1].working_set,
            processos_grandes.processos[1].recursos,
            {});
        verificar(ignorado.pid == 0 && valido.pid == 1 &&
                      estado_igual(
                          despachante, 0,
                          so::EstadoProcessoControlado::rejeitado),
                  "processo ignorado reserva o PID original no despachante");
    }
}

} // namespace

int main() {
    try {
        testar_exemplo_oficial();
        testar_feedback_e_tempo_real();
        testar_aging();
        testar_limite_das_filas();
        testar_memoria_particoes_e_reutilizacao();
        testar_lru_local_e_isolamento();
        testar_processamento_integral_referencias();
        testar_recursos();
        testar_admissao_conjunta();
        testar_parsers_e_entradas_invalidas();
    } catch (const std::exception& erro) {
        ++falhas;
        std::cerr << "[EXCECAO] " << erro.what() << '\n';
    }

    std::cout << '\n' << testes << " verificacoes executadas: "
              << (falhas == 0 ? "todas passaram" :
                  std::to_string(falhas) + " falharam")
              << ".\n";
    return falhas == 0 ? 0 : 1;
}
