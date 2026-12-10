#include <stdio.h>
#include "mipes_types.h"
#include "report.h"

int gerar_arquivo(ResultadoSimulacao *res){
    FILE *fp;
    fp = fopen("relatorio_simulacao.txt", "w");
    if (fp == NULL){
        fprintf(stderr, "Nao foi possivel gerar o arquivo do relatorio.\n");
        return 1;
    }

    fprintf(fp, "Total de ciclos: %d\n", ResultadoSimulacao.total_ciclos);
    for(int i = 0; i < 256; i++){
        switch(ResultadoSimulacao.hazards[i].tipo){
            case 0:
                fprintf(fp, "Tipo de hazard: Data Hazard\n");
                fprintf(fp, "Instrucao produtora: %d\n", ResultadoSimulacao.hazards[i].produtor);
                fprintf(fp, "Instrucao dependente: %d\n", ResultadoSimulacao.hazards[i].dependente);
                break;
            case 1:
                fprintf(fp, "Tipo de hazard: Data Hazard\n");
                fprintf(fp, "Instrucao produtora: %d\n", ResultadoSimulacao.hazards[i].produtor);
                fprintf(fp, "Instrucao dependente: %d\n", ResultadoSimulacao.hazards[i].dependente);
                break;
            case 2:
                fprintf(fp, "Tipo de hazard: Data Hazard\n");
                fprintf(fp, "Instrucao produtora: %d\n", ResultadoSimulacao.hazards[i].produtor);
                fprintf(fp, "Instrucao dependente: %d\n", ResultadoSimulacao.hazards[i].dependente);
                break;    
        }
    }
        

}