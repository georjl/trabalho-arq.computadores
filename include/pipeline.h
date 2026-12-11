#ifndef PIPELINE_H
#define PIPELINE_H

#include "mips_types.h"

typedef enum {
    cel_vazio ,  //vazio                                          
    cel_normal, //funcionando normal
    cel_espera,    // aparece em if e id
    cel_bolha,              // so aparece em ex, nos estagios     
    cel_descarte,           // flush pelo beq so em if e id
    cel_leitura,//so em ID, no ciclo em que sai da espera; ver LinhaCiclo.regs_lidos
} TipoCelula;

typedef struct {
    TipoCelula tipo;
    int        instr;
} Celula;

typedef struct {
    Celula estagio[5];        // IF, ID, EX, MEM, WB
    char   regs_lidos[32];   // usado quando ID e CEL_LEITURA 
} LinhaCiclo;






typedef enum { HZ_RAW, HZ_LOAD_USE, HZ_CONTROLE } tipohazard; //lista de nomes para os tipos de hazard que o programa reconhece
/*pra eu lembrar dps: Hz_Raw: qnd a instrucao precisa de um registrador que 
a anterior nn escreveu
hz_load_use: msm coisa, mas para lw
hz_controle: beq tomado */




typedef struct {
    tipohazard tipo; //qual dos 3 
    int  produtor;
    int  dependente;
    char registradores[32];
    int  ciclo_espera;
    int  ciclo_inicio;
    int  ciclo_fim;
    int  descartadas[2];
    int  num_descartadas;
    int  alvo;
} Hazard;



typedef struct {
    LinhaCiclo ciclos[1000];   
    int        total_ciclos;

    Hazard     hazards[256];
    int        num_hazards;

    int        concluidas;
    int        descartadas;         
    int        ciclos_espera_raw;
    int        ciclos_espera_load_use;
    int        bolhas;  
/* slide 33 d:
total de esperas = ciclos_espera_raw + ciclos_espera_load_use
CPI = total_ciclos / concluidas*/
} ResultadoSimulacao;


int simularpipeline(const ProgramaMIPS *prog, ResultadoSimulacao *res);







#endif
