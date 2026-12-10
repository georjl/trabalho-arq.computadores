#include <stdio.h>
#include "mips_types.h"
#include "report.h"
#define LARGURA_CELULA 7

void imprime_celula(FILE *saida, Celula c){
    char buf[24] = "";
    switch(c.tipo){
        case cel_vazio: snprintf(buf, sizeof buf, ".");
            break;
        case cel_normal: snprintf(buf, sizeof buf, "I%d", c.instr);
            break;
        case cel_espera: snprintf(buf, sizeof buf, "[I%d]", c.instr);
            break;
        case cel_bolha: snprintf(buf, sizeof buf, "B");
            break;        
        case cel_descarte: snprintf(buf, sizeof buf, "X%d", c.instr);
            break;
        case cel_leitura: snprintf(buf, sizeof buf, "I%d*", c.instr);
            break;
    }
    fprintf(saida, " %-*s |", LARGURA_CELULA, buf);
}

void escrever_relatorio(FILE *saida, ResultadoSimulacao *res){

    fprintf(saida, "Total de ciclos: %d\n", (*res).total_ciclos);
    for(int i = 0; i < (*res).num_hazards ; i++){
        fprintf(saida, "\nHazard %d:\n", i + 1);
        switch((*res).hazards[i].tipo){
            case HZ_RAW:
                fprintf(saida, "Tipo de hazard: Data Hazard\n");
                break;
            case HZ_LOAD_USE:
                fprintf(saida, "Tipo de hazard: Load Use Hazard\n");
                break;
            case HZ_CONTROLE:
                fprintf(saida, "Tipo de hazard: Control Hazard\n");
                break;    
        }

        fprintf(saida, "Instrucao produtora: I%d\n", (*res).hazards[i].produtor);
        fprintf(saida, "Instrucao dependente: I%d\n", (*res).hazards[i].dependente);
        fprintf(saida, "Registradores envolvidos: \n", (*res).hazards[i].registradores);
        for(int k = 0; k < 32; k++){
            if((*res).hazards[i].registradores[k] == 1){
                fprintf(saida, "$%d ", k);
            }
        }
        fprintf(saida, "\nCiclos de espera: %d\n", (*res).hazards[i].ciclo_espera);

        if((*res).hazards[i].tipo == HZ_CONTROLE){
            fprintf(saida, "Instrucoes descartadas: ");
            for (int j = 0; j < (*res).hazards[i].num_descartadas; j++){
                fprintf(saida, "I%d", (*res).hazards[i].descartadas[j]);
                if (j == ((*res).hazards[i].num_descartadas) - 1){
                    fprintf(saida, "\n");
                } else {
                    fprintf(saida, " ");
                }
            } 
        }

    }

    fprintf(saida, "\nTotal de instrucoes concluidas: %d\n", (*res).concluidas);
    fprintf(saida, "Total de instrucoes descartadas: %d\n", (*res).descartadas);
    fprintf(saida, "Total de ciclos de espera: %d\n", (*res).ciclos_espera_raw + (*res).ciclos_espera_load_use);
    fprintf(saida, "Total de bolhas: %d\n", (*res).bolhas);

    double cpi = (double) (*res).total_ciclos/(*res).concluidas;
    fprintf(saida, "CPI: %.3f\n", cpi);

    fprintf(saida, "\nTabela do pipeline:\n");
    fprintf(saida, "| %4s | %-*s | %-*s | %-*s | %-*s |\n", "Ciclo", LARGURA_CELULA, "IF", LARGURA_CELULA, "ID", LARGURA_CELULA, "EX", LARGURA_CELULA, "MEM", LARGURA_CELULA, "WB");
    fprintf(saida, "------+");

    for(int j = 0; j < 5; j++){
        for(int k = 0; k < LARGURA_CELULA + 2; k++){
            fprintf(saida, "-");
        }
        fprintf(saida, "+");
    }
    fprintf(saida, "\n");

    for (int i = 0; i < (*res).total_ciclos; i++){
        fprintf(saida, "| %4d |", i + 1);
        for (int j = 0; j < 5; j++){
            imprime_celula(saida, (*res).ciclos[i].estagio[j]);
            /*if((*res).ciclos[i].estagio[j].tipo == cel_vazio){
                fprintf(saida, " |");
            } else if((*res).ciclos[i].estagio[j].tipo == cel_normal){
                fprintf(saida, " I%d |", (*res).ciclos[i].estagio[j].instr);
            } else if((*res).ciclos[i].estagio[j].tipo == cel_espera){
                fprintf(saida, " I%d (espera) |", (*res).ciclos[i].estagio[j].instr);
            } else if((*res).ciclos[i].estagio[j].tipo == cel_bolha){
                fprintf(saida, " Bolha |");
            } else if((*res).ciclos[i].estagio[j].tipo == cel_descarte){
                fprintf(saida, " I%d (descarte) |", (*res).ciclos[i].estagio[j].instr);
            } else if((*res).ciclos[i].estagio[j].tipo == cel_leitura){
                fprintf(saida, " I%d: lendo registradores ", (*res).ciclos[i].estagio[j].instr);
                for(int k = 0; k < 32; k++){
                    if((*res).ciclos[i].regs_lidos[k] == 1){
                        fprintf(saida, "$%d ", k);
                    }
                }
                fprintf(saida, "|");
            }*/         
        }
        fprintf(saida, "\n");
    }

    fprintf(saida, "\nLegenda: I# = normal; [I#] = espera; B = bolha; X# = descarte; I#* = Leitura em ID.\n");

    int alguma_celula_leitura = 0;
    for (int i = 0; i < (*res).total_ciclos; i++) {
        for (int j = 0; j < 5; j++) {
            if ((*res).ciclos[i].estagio[j].tipo != cel_leitura){
                continue;
            } 
            if (alguma_celula_leitura == 0) {
                fprintf(saida, "\nRegistradores lidos em ID:\n");
                alguma_celula_leitura = 1;
            }
            fprintf(saida, "  Ciclo %d, I%d: ", i + 1, (*res).ciclos[i].estagio[j].instr + 1);
            int primeiro_registrador = 1;
            for (int k = 0; k < 32; k++) {
                if ((*res).ciclos[i].regs_lidos[k]) {
                    fprintf(saida, "%s$%d", (primeiro_registrador == 1) ? "" : ", ", k);
                    primeiro_registrador = 0;
                }
            }
            if (primeiro_registrador == 1){
                fprintf(saida, "(nenhum)");
            } 
            fprintf(saida, "\n");
        }
    }

}

void mostrar_relatorio(ResultadoSimulacao *res) { escrever_relatorio(stdout, res); }

int gerar_arquivo(ResultadoSimulacao *res){
    FILE *fp;
    fp = fopen("relatorio_simulacao.txt", "w");
    if (fp == NULL){
        fprintf(stderr, "Nao foi possivel gerar o arquivo do relatorio.\n");
        return 1;
    }

    escrever_relatorio(fp, res);

    return 0;
}