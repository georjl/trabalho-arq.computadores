#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "parser.h"
#include "mips_types.h"

#define CAPACIDADE_INICIAL_INSTRUCAO 16
#define CAPACIDADE_INICIAL_ROTULO 8

//remove os espaços em branco, tabulcoes e quebras de linha 
static char *remover_espacos(char *str){
    char *inicio = str;
    char *fim;
    if(str == NULL){
        return NULL;
    }
    //avanca o ponteiro enquanto tiver espaço/tabulaçao/quebra de linha no inicio 
    while(*inicio != '\0' && isspace((unsigned char)*inicio)){ // essa isspace verifica se um caractere e' um espaço em branco de formatacao
        inicio++;
    }
    //se tiver no fim da string a linha inteira so tinha espaços
    if(*inicio == '\0'){
        *str = '\0';
        return str;
    }
    //aponta pro ultimo caractere antes do '\0' e recua enquanto for espaço 
    fim = inicio + strlen(inicio) - 1;
    while(fim > inicio && isspace((unsigned char)*fim)){
        fim--;
    }
    *(fim + 1) = '\0';
    return inicio;
}

//remove tudo a partir do primeiro '#' (comentarios de linha ou fim de linha
static void remover_comentario(char *linha){
    char *hash;
    if(linha == NULL){
        return;
    }
    hash = strchr(linha, '#'); //essa strchr procura a primeira vez que o caractere aparece dentro da string
    if(hash != NULL){
        *hash = '\0';
    }
}
//ignora linhas vazias ou diretivas de montagem (que começam com '.'
static int linha_ignorada(const char *linha_limpa) {
    if(linha_limpa == NULL || linha_limpa[0] == '\0'){
        return 1;
    }
    if(linha_limpa[0] == '.'){
        return 1;
    }
    return 0;
}
//garante capacidade suficiente em prog->instrucoes pra mais um elemento
static int garantir_capacidade_instrucoes(ProgramaMIPS *prog) {
    int nova_capacidade;
    Instrucao *novo_vetor;
    if(prog->cap_instrucoes == 0){
        nova_capacidade = CAPACIDADE_INICIAL_INSTRUCAO;
        novo_vetor = malloc((size_t)nova_capacidade * sizeof(Instrucao));
        if(novo_vetor == NULL){
            printf("Erro: falha ao alocar memoria para instrucoes.\n");
            return -1;
        }
        prog->instrucoes = novo_vetor;
        prog->cap_instrucoes = nova_capacidade;
        return 0;
    }
    if (prog->qtd_instrucoes >= prog->cap_instrucoes){
        nova_capacidade = prog->cap_instrucoes * 2;
        novo_vetor = realloc(prog->instrucoes, (size_t)nova_capacidade * sizeof(Instrucao));
        if(novo_vetor == NULL){
            printf("Erro: falha ao realocar memoria para instrucoes.\n");
            return -1;
        }
        prog->instrucoes = novo_vetor;
        prog->cap_instrucoes = nova_capacidade;
    }
    return 0;
}
//msm coisa da anterior so q em prog->rotulos
static int garantir_capacidade_rotulos(ProgramaMIPS *prog){
    int nova_capacidade;
    Rotulo *novo_vetor;
    if(prog->cap_rotulos == 0){
        nova_capacidade = CAPACIDADE_INICIAL_ROTULO;
        novo_vetor = malloc((size_t)nova_capacidade * sizeof(Rotulo));
        if(novo_vetor == NULL){
            printf("Erro: falha ao alocar memoria para rotulos.\n");
            return -1;
        }
        prog->rotulos = novo_vetor;
        prog->cap_rotulos = nova_capacidade;
        return 0;
    }
    if(prog->qtd_rotulos >= prog->cap_rotulos){
        nova_capacidade = prog->cap_rotulos * 2;
        novo_vetor = realloc(prog->rotulos, (size_t)nova_capacidade * sizeof(Rotulo));
        if(novo_vetor == NULL){
            printf("Erro: falha ao realocar memoria para rotulos.\n");
            return -1;
        }
        prog->rotulos = novo_vetor;
        prog->cap_rotulos = nova_capacidade;
    }
    return 0;
}
//registra um rotulo associando o nome com o indice da instrucao alvo
static int adicionar_rotulo(ProgramaMIPS *prog, const char *nome, int indice_instrucao){
    Rotulo *destino;
    if(prog == NULL || nome == NULL || nome[0] == '\0'){
        return -1;
    }
    if(strlen(nome) >= MIPS_MAX_ROTULO){
        printf("Erro: nome de rotulo excede o limite permitido: %s\n", nome);
        return -1;
    }
    if(garantir_capacidade_rotulos(prog) != 0){
        return -1;
    }
    destino = &prog->rotulos[prog->qtd_rotulos];
    snprintf(destino->nome, MIPS_MAX_ROTULO, "%s", nome);
    destino->indice_instrucao = indice_instrucao;
    prog->qtd_rotulos++;
    return 0;
}
//identifica o opcode em maiusculas ou minusculas (ADD, SUB, LW, SW, BEQ
static TipoOpcode identificar_opcode(const char *operacao){
    char upper[16];
    size_t i = 0;
    if(operacao == NULL || operacao[0] == '\0'){
        return OP_INVALIDA;
    }
    while(operacao[i] != '\0' && i < sizeof(upper) - 1){
        upper[i] = (char)toupper((unsigned char)operacao[i]);
        i++;
    }
    upper[i] = '\0';
    if(strcmp(upper, "ADD") == 0) return OP_ADD;
    if(strcmp(upper, "SUB") == 0) return OP_SUB;
    if(strcmp(upper, "LW")  == 0) return OP_LW;
    if(strcmp(upper, "SW")  == 0) return OP_SW;
    if(strcmp(upper, "BEQ") == 0) return OP_BEQ;
    return OP_INVALIDA;
}
//inicia uma Instrucao com valores neutros antes da decodificaçao 
static void iniciar_instrucao(Instrucao *instrucao, int indice, int linha_num, const char *original) {
    memset(instrucao, 0, sizeof(*instrucao)); //memset pra zerar a estrutura
    instrucao->indice = indice;
    instrucao->linha_arquivo = linha_num;
    snprintf(instrucao->identificador_exibicao, MIPS_MAX_ID_INST, "I%d", indice + 1);
    if (original != NULL) {
        snprintf(instrucao->texto_original, MIPS_MAX_TEXTO, "%s", original);
    }
    instrucao->formato = FMT_DESCONHECIDO;
    instrucao->opcode = OP_INVALIDA;
    //-1 pra nao indicar o "nao preenchido"
    instrucao->rs = -1;
    instrucao->rt = -1;
    instrucao->rd = -1;
    instrucao->imm = 0;
    instrucao->alvo_rotulo[0] = '\0';
    instrucao->alvo_indice = -1;
}
//pega deslocamento e registrador de expressoes no formato "offsetq($reg)" - offset: deslocamento)
static int parse_deslocamento_base(const char *expressao, int *saida_imm, char *saida_reg, size_t tam_reg) {
    const char *abre_parentese;
    const char *fecha_parentese;
    char deslocamento_buf[32];
    char *endptr;
    size_t tam_deslocamento;
    size_t tam_token_registrador;
    long valor_imm;
    if(expressao == NULL || saida_imm == NULL || saida_reg == NULL || tam_reg == 0){
        return -1;
    }
    abre_parentese = strchr(expressao, '(');
    fecha_parentese = strchr(expressao, ')');
    if(abre_parentese == NULL || fecha_parentese == NULL || fecha_parentese <= abre_parentese + 1){
        return -1;
    }
    tam_deslocamento = (size_t)(abre_parentese - expressao);
    if(tam_deslocamento == 0 || tam_deslocamento >= sizeof(deslocamento_buf)){
        return -1;
    }
    memcpy(deslocamento_buf, expressao, tam_deslocamento); //copia n bytes da memória orig pra dest
    deslocamento_buf[tam_deslocamento] = '\0';
    remover_espacos(deslocamento_buf);
    valor_imm = strtol(deslocamento_buf, &endptr, 10); //strtol converte texto em num inteiro long na base 10
    if(endptr == deslocamento_buf || *endptr != '\0'){  
        return -1;
    }
    tam_token_registrador = (size_t)(fecha_parentese - (abre_parentese + 1));
    if(tam_token_registrador == 0 || tam_token_registrador >= tam_reg){
        return -1;
    }
    memcpy(saida_reg, abre_parentese + 1, tam_token_registrador);
    saida_reg[tam_token_registrador] = '\0';
    remover_espacos(saida_reg);
    *saida_imm = (int)valor_imm;
    return 0;
}
//decodifica os operandos de acordo com o opcode da instrucao
static int decodifica_operando(Instrucao *instrucao, const char *resto_linha, int linha_num){
    char copia[MIPS_MAX_TEXTO];
    char *partes[4];
    int qtd_partes = 0;
    char *token;

    if(instrucao == NULL || resto_linha == NULL){
        return -1;
    }
    snprintf(copia, sizeof(copia), "%s", resto_linha);
    token = strtok(copia, ",");
    while (token != NULL && qtd_partes < 4) {
        partes[qtd_partes] = remover_espacos(token);
        qtd_partes++;
        token = strtok(NULL, ",");
    }
    if(instrucao->opcode == OP_ADD || instrucao->opcode == OP_SUB){
        /* Formato esperado: rd, rs, rt */
        int rd_indice, rs_indice, rt_indice;
        if(qtd_partes != 3){
            printf("Erro de sintaxe na linha %d: esperado 'rd, rs, rt'.\n", linha_num);
            return -1;
        }
        rd_indice = registrar_para_indice(partes[0]);
        rs_indice = registrar_para_indice(partes[1]);
        rt_indice = registrar_para_indice(partes[2]);
        if(rd_indice < 0 || rs_indice < 0 || rt_indice < 0){
            printf("Erro de registrador na linha %d.\n", linha_num);
            return -1;
        }
        instrucao->formato = FMT_REGISTRADOR;
        instrucao->rd = rd_indice;
        instrucao->rs = rs_indice;
        instrucao->rt = rt_indice;
        return 0;
    }
    if(instrucao->opcode == OP_LW || instrucao->opcode == OP_SW){
        //formato esperado: rt, imm(rs) 
        int rt_indice, rs_indice, imm_valor;
        char reg_base[32];
        if(qtd_partes != 2){
            printf("Erro de sintaxe na linha %d: esperado 'rt, imm(rs)'.\n", linha_num);
            return -1;
        }
        rt_indice = registrar_para_indice(partes[0]);
        if(rt_indice < 0){
            printf("Erro de registrador na linha %d.\n", linha_num);
            return -1;
        }
        if(parse_deslocamento_base(partes[1], &imm_valor, reg_base, sizeof(reg_base)) != 0){
            printf("Erro de endereco de memoria na linha %d: %s\n", linha_num, partes[1]);
            return -1;
        }
        rs_indice = registrar_para_indice(reg_base);
        if(rs_indice < 0){
            printf("Erro de registrador base na linha %d: %s\n", linha_num, reg_base);
            return -1;
        }
        instrucao->formato = FMT_IMEDIATAS;
        instrucao->rt = rt_indice;
        instrucao->rs = rs_indice;
        instrucao->imm = imm_valor;
        instrucao->rd = -1; //LW e SW nao usam campo rd como destino tipo-R 
        return 0;
    }
    if(instrucao->opcode == OP_BEQ){
        //formato esperado: rs, rt, ROTULO 
        int rs_indice, rt_indice;
        if(qtd_partes != 3 || partes[2][0] == '\0'){
            printf("Erro de sintaxe na linha %d: esperado 'rs, rt, ROTULO'.\n", linha_num);
            return -1;
        }
        rs_indice = registrar_para_indice(partes[0]);
        rt_indice = registrar_para_indice(partes[1]);
        if(rs_indice < 0 || rt_indice < 0){
            printf("Erro de registrador na linha %d.\n", linha_num);
            return -1;
        }
        if(strlen(partes[2]) >= MIPS_MAX_ROTULO){
            printf("Erro: nome de rotulo muito longo na linha %d.\n", linha_num);
            return -1;
        }
        instrucao->formato = FMT_IMEDIATAS;
        instrucao->rs = rs_indice;
        instrucao->rt = rt_indice;
        instrucao->rd = -1;
        snprintf(instrucao->alvo_rotulo, MIPS_MAX_ROTULO, "%s", partes[2]);
        return 0;
    }
    return -1;
}
//resolve alvo_rotulo para alvo_indice comparando com prog->rotulos
static int resolve_rotulos(ProgramaMIPS *prog) {
    int i, j;
    for(i = 0; i < prog->qtd_instrucoes; i++){
        Instrucao *instrucao = &prog->instrucoes[i];
        if(instrucao->alvo_rotulo[0] != '\0'){
            int encontrado = 0;
            for(j = 0; j < prog->qtd_rotulos; j++){
                if(strcmp(instrucao->alvo_rotulo, prog->rotulos[j].nome) == 0){ 
                    instrucao->alvo_indice = prog->rotulos[j].indice_instrucao;
                    encontrado = 1;
                    break;
                }
            }
            if(!encontrado){
                printf("Erro na linha %d: rotulo '%s' nao encontrado.\n", instrucao->linha_arquivo, instrucao->alvo_rotulo);
                return -1;
            }
        }
    }
    return 0;
}
//inicia a estrutura ProgramaMIPS com ponteiros nulos e os contadores zerados
void programa_iniciar(ProgramaMIPS *prog) {
    if(prog == NULL){
        return;
    }
    prog->instrucoes = NULL;
    prog->qtd_instrucoes = 0;
    prog->cap_instrucoes = 0;
    prog->rotulos = NULL;
    prog->qtd_rotulos = 0;
    prog->cap_rotulos = 0;
}
//libera a memoria dinamica de instrucoes e rotulos e reseta a estrutura
void programa_free(ProgramaMIPS *prog) {
    if(prog == NULL){
        return;
    }
    free(prog->instrucoes);
    free(prog->rotulos);
    programa_iniciar(prog);
}
//converte os nomes ($zero, $t0, $s0 etc) ou numero ($0..$31) pra 0..31
int registrar_para_indice(const char *token_registrador) {
    char buf[32];
    char *limpo;
    char *endptr;
    long num;
    if(token_registrador == NULL){
        return -1;
    }
    snprintf(buf, sizeof(buf), "%s", token_registrador);
    limpo = remover_espacos(buf);
    if(limpo[0] != '$' || limpo[1] == '\0'){
        return -1;
    }
    if(strcmp(limpo, "$zero") == 0) return 0;
    if(strcmp(limpo, "$at") == 0) return 1;
    if(strcmp(limpo, "$v0") == 0) return 2;
    if(strcmp(limpo, "$v1") == 0) return 3;
    if(strcmp(limpo, "$a0") == 0) return 4;
    if(strcmp(limpo, "$a1") == 0) return 5;
    if(strcmp(limpo, "$a2") == 0) return 6;
    if(strcmp(limpo, "$a3") == 0) return 7;
    if(strcmp(limpo, "$t0") == 0) return 8;
    if(strcmp(limpo, "$t1") == 0) return 9;
    if(strcmp(limpo, "$t2") == 0) return 10;
    if(strcmp(limpo, "$t3") == 0) return 11;
    if(strcmp(limpo, "$t4") == 0) return 12;
    if(strcmp(limpo, "$t5") == 0) return 13;
    if(strcmp(limpo, "$t6") == 0) return 14;
    if(strcmp(limpo, "$t7") == 0) return 15;
    if(strcmp(limpo, "$s0") == 0) return 16;
    if(strcmp(limpo, "$s1") == 0) return 17;
    if(strcmp(limpo, "$s2") == 0) return 18;
    if(strcmp(limpo, "$s3") == 0) return 19;
    if(strcmp(limpo, "$s4") == 0) return 20;
    if(strcmp(limpo, "$s5") == 0) return 21;
    if(strcmp(limpo, "$s6") == 0) return 22;
    if(strcmp(limpo, "$s7") == 0) return 23;
    if(strcmp(limpo, "$t8") == 0) return 24;
    if(strcmp(limpo, "$t9") == 0) return 25;
    if(strcmp(limpo, "$k0") == 0) return 26;
    if(strcmp(limpo, "$k1") == 0) return 27;
    if(strcmp(limpo, "$gp") == 0) return 28;
    if(strcmp(limpo, "$sp") == 0) return 29;
    if(strcmp(limpo, "$fp") == 0) return 30;
    if(strcmp(limpo, "$ra") == 0) return 31;
    num = strtol(limpo + 1, &endptr, 10);
    if(endptr != (limpo + 1) && *endptr == '\0' && num >= 0 && num < MIPS_NUM_REGISTRADORES){
        return (int)num;
    }
    return -1;
}
//leitura do arquivo .asm, valida as instruçoes, monta a tabela de rotulos e preenche prog
int carregar_programa_mips(const char *caminho_arquivo, ProgramaMIPS *prog) {
    FILE *fp = NULL;
    char buffer[MIPS_MAX_TEXTO];
    int linha_num = 0;
    if(caminho_arquivo == NULL || prog == NULL){
        return -1;
    }
    programa_iniciar(prog);
    fp = fopen(caminho_arquivo, "r");
    if(fp == NULL){
        printf("Erro: nao foi possivel abrir o arquivo '%s'.\n", caminho_arquivo);
        return -1;
    }
    while(fgets(buffer, sizeof(buffer), fp) != NULL){
        char trabalho[MIPS_MAX_TEXTO];
        char *p;
        char *dois_pontos;
        char *operacao;
        char *resto;
        TipoOpcode op;
        Instrucao nova_instrucao;
        linha_num++;
        snprintf(trabalho, sizeof(trabalho), "%s", buffer);
        remover_comentario(trabalho);
        p = remover_espacos(trabalho);
        if(linha_ignorada(p)){
            continue;
        }
        //trata rotulo isolado ("ALVO:") ou rotulo antes de instruçao ("I1: ADD etc") 
        dois_pontos = strchr(p, ':');
        if(dois_pontos != NULL){
            char rotulo_buf[MIPS_MAX_ROTULO];
            size_t tam_rotulo;
            *dois_pontos = '\0';
            tam_rotulo = (size_t)(dois_pontos - p);
            if(tam_rotulo == 0 || tam_rotulo >= sizeof(rotulo_buf)){
                printf("Erro de rotulo invalido na linha %d.\n", linha_num);
                fclose(fp);
                programa_free(prog);
                return -1;
            }
            memcpy(rotulo_buf, p, tam_rotulo);
            rotulo_buf[tam_rotulo] = '\0';
            p = remover_espacos(rotulo_buf);
            if(adicionar_rotulo(prog, p, prog->qtd_instrucoes) != 0){
                fclose(fp);
                programa_free(prog);
                return -1;
            }
            p = remover_espacos(dois_pontos + 1);
            if(*p == '\0' || *p == '.'){ // rotulo isolado ou rotulo seguido de diretiva (ex: "valor: .word 5")
                continue;
            }
        }
        //separa o primeiro token (operacao) do resto dos operandos 
        operacao = p;
        while (*p != '\0' && !isspace((unsigned char)*p)) { 
            p++;
        }
        if(*p != '\0'){
            *p = '\0';
            resto = remover_espacos(p + 1);
        } else{
            resto = "";
        }
        op = identificar_opcode(operacao);
        if(op == OP_INVALIDA){
            printf("Erro na linha %d: instrucao nao suportada '%s'.\n", linha_num, operacao);
            fclose(fp);
            programa_free(prog);
            return -1;
        }
        if(garantir_capacidade_instrucoes(prog) != 0){
            fclose(fp);
            programa_free(prog);
            return -1;
        }
        iniciar_instrucao(&nova_instrucao, prog->qtd_instrucoes, linha_num, buffer);
        nova_instrucao.opcode = op;
        if(decodifica_operando(&nova_instrucao, resto, linha_num) != 0){
            fclose(fp);
            programa_free(prog);
            return -1;
        }
        prog->instrucoes[prog->qtd_instrucoes] = nova_instrucao;
        prog->qtd_instrucoes++;
    }
    fclose(fp);
    if(resolve_rotulos(prog) != 0){
        programa_free(prog);
        return -1;
    }
    return 0;
}