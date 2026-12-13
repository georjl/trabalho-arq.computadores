#include <stdio.h>
#include "pipeline.h"
#include "mips_types.h"
#include "report.h"

#define LARGURA_CELULA 7

enum { IF = 0, ID, EX, MEM, WB }; // Enumeração para facilitar a leitura posterior do código

void imprime_celula(FILE *saida, Celula c){
    char buf[30] = ""; 
    switch(c.tipo){
        case cel_vazio: snprintf(buf, sizeof buf, "."); break;
        case cel_normal: snprintf(buf, sizeof buf, "I%d", c.instr + 1); break;
        case cel_espera: snprintf(buf, sizeof buf, "[I%d]", c.instr + 1); break;
        case cel_bolha: snprintf(buf, sizeof buf, "B"); break;        
        case cel_descarte: snprintf(buf, sizeof buf, "X%d", c.instr + 1); break;
        case cel_leitura: snprintf(buf, sizeof buf, "I%d*", c.instr + 1); break;

        /* O que o snprintf faz?
           A variável buf recebe uma string de até 30 bytes, e essa string será de acordo com o tipo de célula */

        // Legenda prevista: I# = normal; [I#] = espera; B = bolha; X# = descarte; I#* = Leitura em ID.

    }

    // Esse fprintf alinha a esquerda o texto, e preenche com espaços até chegar ao valor de LARGURA_CELULA
    fprintf(saida, " %-*s |", LARGURA_CELULA, buf);
}

// Essa função recebe os valores dos resultados da simulação, e estrutura a formatação que aparecerá no terminal ou no arquivo salvo
void escrever_relatorio(FILE *saida, const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res){

    fprintf(saida, "Caminho do arquivo analisado: %s\n", arquivo_asm);
      fprintf(saida, "Quantidade de instrucoes identificadas: %d\n", qtd_instrucoes);
    // Tabela estruturada mostrando como o pipeline aconteceu
    fprintf(saida, "\nTABELA DO PIPELINE\n\n");
    fprintf(saida, "| %5s | %-*s | %-*s | %-*s | %-*s | %-*s |\n", "Ciclo", LARGURA_CELULA, "IF", LARGURA_CELULA, "ID", LARGURA_CELULA, "EX", LARGURA_CELULA, "MEM", LARGURA_CELULA, "WB");
    fprintf(saida, "+-------+");

    // Formatando tabela
    for(int j = IF; j <= WB; j++){
        for(int k = 0; k < LARGURA_CELULA + 2; k++){ 
            fprintf(saida, "-");
        }
        fprintf(saida, "+");
    }
    fprintf(saida, "\n");

    // Printando todas as células da tabela
    for (int i = 0; i < res->total_ciclos; i++){
        fprintf(saida, "| %5d |", i + 1);
        for (int j = IF; j <= WB; j++){
            imprime_celula(saida, res->ciclos[i].estagio[j]);       
        }
        fprintf(saida, "\n");
    }

    // Agora sim explicando no programa como é a legenda
    fprintf(saida, "\nLegenda: I# = normal; [I#] = espera; B = bolha; X# = descarte; I#* = Leitura em ID.\n");

    int alguma_celula_leitura = 0; // Não há células de leitura, até que se diga o contrário

    for (int i = 0; i < res->total_ciclos; i++) {
        if (res->ciclos[i].estagio[ID].tipo != cel_leitura){
            continue; // Se a célula não for de leitura, interrompe a execução do bloco, incrementa a linha do ciclo, e testa a condição de novo
        } 

        // Como o for não foi interrompido, percebemos a existência de ao menos uma célula de leitura, e podemos mostrar registradores
        if (!alguma_celula_leitura) {
            fprintf(saida, "\nRegistradores lidos em ID:\n");
            alguma_celula_leitura = 1; 
        }
        fprintf(saida, "  Ciclo %d, I%d: ", i + 1, res->ciclos[i].estagio[ID].instr + 1);

        int primeiro_registrador = 1; // Estamos escrevendo o primeiro registrador, até que se diga o contrário

        for (int k = 0; k < MIPS_NUM_REGISTRADORES; k++) {
            if (res->ciclos[i].regs_lidos[k]){
                fprintf(saida, "%s$%d", (primeiro_registrador == 1) ? "" : ", ", k);
                primeiro_registrador = 0; // Depois que o primeiro registrador é escrito, se implementa vírgulas
            }
        }
        if (primeiro_registrador){
            fprintf(saida, "(nenhum)"); // Pode ser que não haja registradores
        } 
        fprintf(saida, "\n");
        
    }

    // Detalhamento de cada hazard
    if(res->num_hazards > 0) fprintf(saida, "\nDETALHAMENTO DOS HAZARDS\n");

    for(int i = 0; i < res->num_hazards ; i++){
        fprintf(saida, "\nHazard %d:\n", i + 1);
        switch(res->hazards[i].tipo){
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

        fprintf(saida, "Instrucao produtora: I%d\n", res->hazards[i].produtor + 1);
        if(res->hazards[i].tipo != HZ_CONTROLE){
            fprintf(saida, "Instrucao dependente: I%d\n", res->hazards[i].dependente + 1);
        }
        fprintf(saida, "Registradores envolvidos: ");
        for(int k = 0; k < MIPS_NUM_REGISTRADORES; k++){
            if(res->hazards[i].registradores[k]){
                fprintf(saida, "$%d ", k);
            }
        }
        fprintf(saida, "\nCiclos de espera: %d\n", res->hazards[i].ciclo_espera);

        // Caso o hazard seja de controle, detalhar quais instruções foram descartadas
        if(res->hazards[i].tipo == HZ_CONTROLE){
            fprintf(saida, "Instrucoes descartadas: ");
            for (int j = 0; j < res->hazards[i].num_descartadas; j++){
                fprintf(saida, "I%d", res->hazards[i].descartadas[j] + 1);
                if (j == (res->hazards[i].num_descartadas) - 1){
                    fprintf(saida, "\n");
                } else {
                    fprintf(saida, ", ");
                }
            }
            fprintf(saida, "Instrucao alvo: I%d\n", res->hazards[i].alvo + 1); 
        }

    }

    fprintf(saida, "\nDADOS GERAIS\n");
    fprintf(saida, "\nTotal de ciclos: %d\n", res->total_ciclos);
    fprintf(saida, "Total de instrucoes concluidas: %d\n", res->concluidas);
    fprintf(saida, "Total de instrucoes descartadas: %d\n", res->descartadas);
    fprintf(saida, "Total de ciclos de espera: %d\n", res->ciclos_espera_raw + res->ciclos_espera_load_use);
    fprintf(saida, "Total de bolhas: %d\n", res->bolhas);

    double cpi;
    fprintf(saida, "CPI: ");

    // CPI = ciclos dividido por instruções concluidas
    if(res->concluidas > 0){
        cpi = (double) res->total_ciclos/res->concluidas;
        fprintf(saida, "%.3f\n", cpi);
    } else {
        fprintf(saida, "Indefinido\n");
    }

}

// Função que printa o relatório no terminal
void mostrar_relatorio(const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res) { escrever_relatorio(stdout, arquivo_asm, qtd_instrucoes, res); }

// Função para salvar o relatório no arquivo "relatorio_simulacao.txt" (sobreescreve se já existir)
int gerar_arquivo(const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res){
    FILE *fp;
    fp = fopen("relatorio_simulacao.txt", "w");
    // Controle de erro
    if (fp == NULL){
        return -1;
    }

    escrever_relatorio(fp, arquivo_asm, qtd_instrucoes, res);

    fclose(fp);

    return 0;
}