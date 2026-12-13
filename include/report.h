#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "pipeline.h"

void imprime_celula(FILE *saida, Celula c);
void escrever_relatorio(FILE *saida, const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res);
void mostrar_relatorio(const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res);
int gerar_arquivo(const char *arquivo_asm, int qtd_instrucoes, ResultadoSimulacao *res);

#endif