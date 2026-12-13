#include <stdio.h>
#include "mips_types.h"
#include "parser.h"
#include "pipeline.h"
#include "report.h"

int main(int argc, char *argv[]){

    if (argc < 2){
        fprintf(stderr, "Uso: %s <arquivo>\n", argv[0]);
        return 1;
    }

    FILE *caminho_arquivo = fopen(argv[1], "r");
    if (caminho_arquivo == NULL){
        fprintf(stderr, "Caminho <%s> não encontrado!\n", argv[1]);
        return 1;
    }

    fclose(caminho_arquivo);

    ProgramaMIPS prog;
    ResultadoSimulacao res;
    if(carregar_programa_mips(argv[1], &prog) == -1){
        fprintf(stderr, "Não foi possível iniciar o programa!\n");
        return 1; 
    }
    if(simularpipeline(&prog, &res) == -1){
        fprintf(stderr, "Não foi possível simular o pipeline!\n");
        programa_free(&prog);
        return 1; 
    }
    mostrar_relatorio(argv[1],  prog.qtd_instrucoes, &res);
    if(gerar_arquivo(argv[1], prog.qtd_instrucoes,  &res) == -1){
        fprintf(stderr, "Nao foi possivel gerar o arquivo do relatorio.\n");
    }
    
    programa_free(&prog);

    return 0;

}