#ifndef PARSER_H
#define PARSER_H

#include "mips_types.h"

void programa_iniciar(ProgramaMIPS *prog);
void programa_free(ProgramaMIPS *prog);
int carregar_programa_mips(const char *caminho_arquivo, ProgramaMIPS *prog);
int registrar_para_indice(const char *token_registrador);

#endif