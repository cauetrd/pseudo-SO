# pseudo-SO

Simulador acadêmico de um sistema operacional, desenvolvido em C++17 para a
disciplina de Fundamentos de Sistemas Operacionais da UnB. O programa integra
escalonamento de processos, paginação de memória, alocação de dispositivos de
E/S e um sistema de arquivos com alocação contígua.

## Requisitos e ferramentas

- compilador C++ com suporte a C++17, como GCC 8 ou superior;
- GNU Make;
- ambiente UNIX ou compatível com os comandos `mkdir` e `rm`.

O projeto usa somente a biblioteca padrão de C++. A compilação habilita
`-Wall`, `-Wextra` e `-Wpedantic`.

## Organização

- `include/pseudo_so/`: interfaces dos módulos do simulador;
- `include/parsers/`: interfaces de leitura das entradas;
- `src/`: despachante, escalonador, filas, memória, recursos, arquivos e `main`;
- `parsers/`: implementação da leitura dos três arquivos de entrada;
- `input_files/`: exemplo funcional fornecido com o projeto;
- `tests/`: testes de integração e do sistema de arquivos;
- `build/`: executáveis gerados localmente, removidos por `make clean`.

## Módulos

- **Despachante:** coordena admissão, escalonamento, acessos à memória e
  liberação de recursos a cada milissegundo simulado.
- **Escalonador e filas:** mantém quatro prioridades. Processos de tempo real
  usam FIFO sem preempção; processos de usuário usam filas com realimentação,
  quantum de 1 ms e aging após 5 ms de espera.
- **Memória:** administra 20 frames de 1 KiB, sendo 8 exclusivos para tempo
  real e 12 para usuários. Cada processo reserva seu working set, recebe a
  pré-carga da primeira página e usa substituição LRU local.
- **Recursos:** aloca atomicamente 2 impressoras, 1 scanner, 1 modem e 2
  dispositivos SATA. Os recursos são exclusivos e liberados no término.
- **Controlador de admissão:** só admite um processo quando memória e todos os
  dispositivos pedidos estão disponíveis ao mesmo tempo.
- **Sistema de arquivos:** cria arquivos por First-Fit contíguo e permite
  exclusão conforme a prioridade e a propriedade do arquivo.
- **Parsers:** validam formatos, limites, quantidades de campos e valores dos
  arquivos de processos, operações e referências.

## Compilação

Na raiz do projeto, em um terminal UNIX:

```sh
make
```

O executável será criado em `build/dispatcher`.

Para remover executáveis e demais artefatos gerados:

```sh
make clean
```

## Execução

Sem argumentos, o programa usa os exemplos de `input_files/`:

```sh
./build/dispatcher
```

Também é possível informar os três caminhos, nesta ordem:

```sh
./build/dispatcher processos.txt files.txt strings.txt
```

### Arquivo de processos

Cada linha descreve um processo com oito inteiros separados por vírgulas:

```text
<chegada>, <prioridade>, <tempo de CPU>, <working set>, <impressoras>, <scanners>, <modems>, <SATA>
```

As prioridades válidas são de 0 a 3. A prioridade 0 identifica tempo real e
não pode solicitar E/S. O tempo de CPU e o working set devem ser positivos.
Há no máximo 1000 processos, que recebem PIDs sequenciais a partir de zero.

### Arquivo do sistema de arquivos

A primeira linha contém a quantidade de blocos do disco e a segunda, a
quantidade de arquivos inicialmente gravados. Cada arquivo inicial usa:

```text
<nome>, <primeiro bloco>, <quantidade de blocos>
```

As linhas restantes são operações. O código `0` cria e o código `1` exclui:

```text
<pid>, 0, <nome>, <quantidade de blocos>
<pid>, 1, <nome>
```

Assim, `1, 0, E, 2` cria o arquivo `E` com dois blocos.

### Arquivo de referências

Existe uma linha por processo, na mesma ordem do arquivo de processos. Cada
linha contém números de página não negativos separados por vírgulas. Uma linha
vazia representa um processo sem referências de memória.

## Exemplo

```sh
make
./build/dispatcher input_files/processes.txt input_files/files.txt input_files/string.txt
```

Com os arquivos incluídos no repositório, a execução termina com 7 faltas de
página para P0, 15 para P1 e o mapa de disco `D D D Y 0 Z Z Z E E`.

## Testes

Para compilar e executar toda a suíte:

```sh
make test
```

Os testes cobrem o exemplo completo, tempos de chegada, preempção,
realimentação, aging, FIFO de tempo real, bloqueio e desbloqueio, disputa e
reutilização de frames e dispositivos, LRU local, isolamento, admissão
conjunta, permissões, First-Fit e entradas inválidas. Os conjuntos também podem
ser executados separadamente:

```sh
make test_dispatcher
make test_arquivos
```

## Decisões de implementação

- O relógio do despachante avança em ticks de 1 ms; faltas de página não
  consomem ticks extras.
- Um processo de usuário que consome o quantum desce um nível, até a
  prioridade 3. O aging promove quem aguarda 5 ms.
- O working set completo é reservado na admissão. A primeira página da string
  é pré-carregada sem contabilizar falta; todas as referências, inclusive a
  primeira, são depois processadas normalmente.
- A substituição LRU escolhe apenas frames reservados pelo próprio processo.
- Memória e E/S são avaliadas antes de qualquer alocação, evitando retenção
  parcial e espera circular.
- Arquivos permanecem no disco após o término dos processos. Processos de
  tempo real podem excluir qualquer arquivo; usuários, apenas os que criaram.

## Alteração pós apresentação

Um working set acima da capacidade da partição (8 páginas para tempo real,
12 para usuários) faz o processo ser ignorado; a linha ainda reserva seu PID,
mantendo os PIDs seguintes e a correspondência com as linhas de referências.
