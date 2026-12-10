#ifndef MIPS_TYPES_H
#define MIPS_TYPES_H

#define MIPS_MAX_TEXTO 128
#define MIPS_MAX_ROTULO 64
#define MIPS_MAX_ID_INST 16
#define MIPS_NUM_REGISTRADORES 32

typedef enum {
    FMT_DESCONHECIDO = 0,
    FMT_REGISTRADOR,
    FMT_IMEDIATAS
} FormatoInstrucao;

// operações suportadas pelo simulador (ADD, SUB, LW, SW e BEQ) 
typedef enum {          // enumeraçao dos opcodes pra facilitar a validação e execução das instruçoes
    OP_INVALIDA = -1,
    OP_ADD = 0,
    OP_SUB,
    OP_LW,
    OP_SW,
    OP_BEQ
} TipoOpcode;

typedef struct {
    char nome[MIPS_MAX_ROTULO];
    int indice_instrucao; // indice da instrução alvo (0, 1, 2...) 
} Rotulo;

typedef struct {
    int indice;                        // posiçao sequencial no vetor (0, 1, 2...) 
    char identificador_exibicao[MIPS_MAX_ID_INST];// "I1", "I2"... ou rótulo
    int linha_arquivo;                 // numero da linha original no .asm 
    char texto_original[MIPS_MAX_TEXTO];
    FormatoInstrucao formato;          // guarda o formato e a operaçao convertidos para os respectivos enums.
    TipoOpcode opcode;
    int rs;                            // origem 1 (0..31) ou -1 se nao for aplicável 
    int rt;                            // origem 2 / LW destino / SW dado (0..31) ou -1 
    int rd;                            // destino em ADD/SUB (0..31) ou -1 
    int imm;                           // deslocamento em LW/SW
    char alvo_rotulo[MIPS_MAX_ROTULO]; // rótulo de destino em BEQ 
    int alvo_indice;                   // índice resolvido da instruçao alvo ou -1
} Instrucao;

/* junta os vetores dinâmicos de instrucao e rotulo junto com suas quantidades atuais e capacidades alocadas, 
sem depender de um número fixo pequeno de linhas no arquivo de entrada*/
typedef struct {
    Instrucao *instrucoes;
    int qtd_instrucoes;
    int cap_instrucoes;
    Rotulo *rotulos;
    int qtd_rotulos;
    int cap_rotulos;
} ProgramaMIPS;

#endif