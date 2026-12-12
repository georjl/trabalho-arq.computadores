#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "pipeline.h"

void imprime_celula(FILE *saida, Celula c);
void escrever_relatorio(FILE *saida, ResultadoSimulacao *res);
void mostrar_relatorio(ResultadoSimulacao *res);
int gerar_arquivo(ResultadoSimulacao *res);

#endif