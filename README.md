# trabalho-arq.computadores

# Simulador de Pipeline MIPS (5 Estágios)

O programa em linguagem C lê um arquivo contendo instruções em Assembly MIPS, simula sua execução em um pipeline clássico de 5 estágios (`IF`, `ID`, `EX`, `MEM`, `WB`), identifica ocorrências de *hazards* (conflitos de dados e de controle) e gera um relatório detalhado da simulação.

---

## Estrutura do Projeto

    mips-pipeline-sim/
    ├── Makefile            # automação da compilação
    ├── README.md           # documentação do projeto
    ├── include/            # arquivos de cabeçalho (.h) compartilhados
    │   ├── mips_types.h    # tipos, enums e structs globais (Instrução, Rótulo, etc.)
    │   ├── parser.h        # interface do leitor/decodificador MIPS
    │   ├── pipeline.h      # interface do simulador de pipeline e detecção de hazards
    │   └── report.h        # interface do gerador de métricas e relatório
    ├── src/                # implementação em C (.c)
    │   ├── main.c          # ponto de entrada e integração dos módulos
    │   ├── parser.c        # leitura do arquivo .asm, rótulos e decodificação
    │   ├── pipeline.c      # lógica de ciclos, estágios e hazards
    │   └── report.c        # formatação do relatório final (terminal e/ou arquivo)
    ├── tests/              # arquivos Assembly MIPS (.asm) para validação
    └── docs/               # anotações e diagramas de apoio

---

## Compilação e Execução

### Pré-requisitos
* Compilador `gcc`
* Utilitário `make`

### Como compilar
Na raiz do projeto, execute:

    make

Para limpar os arquivos objeto (`.o`) e o executável gerado:

    make clean

### Como executar
Passe o caminho do arquivo Assembly MIPS como argumento:

    ./simulador_mips tests/01_basico.asm

---

## Divisão da Equipe e Módulos

| Integrante | Módulo | Arquivos Principais | Responsabilidades |
| :--- | :--- | :--- | :--- |
| **Jorge** | **Parte 1: Parser e Representação** | `include/mips_types.h`<br>`include/parser.h`<br>`src/parser.c` | Leitura do arquivo `.asm`, limpeza de comentários/espaços, mapeamento de rótulos (`labels`) e decodificação das instruções (`R`, `I`, `J`) e registradores. |
| **Ana** | **Parte 2: Pipeline e Hazards** | `include/pipeline.h`<br>`src/pipeline.c` | Simulação ciclo a ciclo dos 5 estágios (`IF` -> `WB`), detecção de *hazards* de dados (RAW / *load-use*) e de controle (*branches*/*jumps*), inserção de *stalls*/*bubbles*. |
| **Gabriel** | **Parte 3: Relatório e Testes** | `include/report.h`<br>`src/report.c`<br>`tests/*.asm` | Cálculo de métricas (total de ciclos, instruções concluídas, CPI, contagem de *stalls*), geração do relatório final e criação dos casos de teste em Assembly. |

*(O arquivo `src/main.c` integra os três módulos e será ajustado em conjunto conforme as interfaces ficarem prontas.)*

---

## Fluxo de Trabalho no Git

1. **Nunca faça alterações diretas na branch `main`.** A `main` deve conter apenas código que compila sem erros.
2. **Crie uma branch para a sua parte:**
   * Parser: `git checkout -b feat/parser`
   * Pipeline: `git checkout -b feat/pipeline`
   * Relatório/Testes: `git checkout -b feat/relatorio`
3. **Atualize seu repositório local antes de começar:**

       git checkout main
       git pull origin main

4. **Combine alterações em `include/`:** como os arquivos `.h` definem as `structs` e assinaturas usadas por todos, avise o grupo antes de alterar campos já acordados.
5. **Finalize sua tarefa com Pull Request (PR):** ao concluir uma funcionalidade e testar a compilação com `make`, abra um PR para revisão dos demais integrantes antes do *merge* na `main`.