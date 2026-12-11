#include <string.h>
#include "pipeline.h"

#define MAX_CICLOS   1000
#define MAX_HAZARDS  256

enum { IF = 0, ID, EX, MEM, WB };   // posicoes do vetor de estagios

//O que esta em um estagio durante a simulacao
typedef enum { SLOT_VAZIO, SLOT_INSTR, SLOT_BOLHA } TipoSlot;
typedef struct {
    TipoSlot tipo;
    int      instr;   // indice da instrucao quando tipo == SLOT_INSTR 
} Slot;



 static int reg_destino(const Instrucao *in){
    switch (in->opcode) {
    case OP_ADD:
    case OP_SUB: return in->rd;
    case OP_LW:  return in->rt;
    default:     return -1;
    }
}

static int regs_origem(const Instrucao *in, int origem[2]){
    int n = 0;
    switch (in->opcode) {
    case OP_ADD:
    case OP_SUB:
    case OP_SW:
    case OP_BEQ:
        origem[n++] = in->rs;
        origem[n++] = in->rt;
        break;
    case OP_LW:
        origem[n++] = in->rs;
        break;
    default:
        break;
    }
    return n;
}


static int escreve_em(const ProgramaMIPS *prog, Slot s, int r){
    if (s.tipo != SLOT_INSTR || r <= 0 || r >= 32) return 0;
    return reg_destino(&prog->instrucoes[s.instr]) == r;
}


static int desvio_tomado(const Instrucao *in){
    return in->opcode == OP_BEQ && in->rs == in->rt;
}

// Busca a instrucao de indice *pc para IF (ou vazio se o programa acabou)
static Slot buscar(const ProgramaMIPS *prog, int *pc){
    Slot s = { SLOT_VAZIO, -1 };
    if (*pc < prog->qtd_instrucoes) {
        s.tipo = SLOT_INSTR;
        s.instr = *pc;
        (*pc)++;
    }
    return s;
}

static Celula celula(Slot s, TipoCelula tipo_se_instr){
    Celula c = { cel_vazio, -1 };
    if (s.tipo == SLOT_INSTR) {
        c.tipo = tipo_se_instr;
        c.instr = s.instr;
    }
    return c;
}



int simularpipeline(const ProgramaMIPS *prog, ResultadoSimulacao *res){
    Slot est[5], prox[5];
    Hazard *espera_atual = NULL;   // hazard que esta segurando ID agora 
    int pc = 0;
    int e;

    memset(res, 0, sizeof(*res));
    if (prog == NULL || prog->qtd_instrucoes <= 0) return 0;

    for (e = 0; e < 5; e++) { est[e].tipo = SLOT_VAZIO; est[e].instr = -1; }
    est[IF] = buscar(prog, &pc);   // ciclo 1: IF busca a primeira

    for (;;) {
        int ciclo = res->total_ciclos + 1;
        int desvio = 0, stall = 0, saiu_da_espera = 0;
        LinhaCiclo *linha;

        if (res->total_ciclos >= MAX_CICLOS) return -1;   
        linha = &res->ciclos[res->total_ciclos];

    
        if (est[EX].tipo == SLOT_INSTR &&
            desvio_tomado(&prog->instrucoes[est[EX].instr])) {
            int alvo = prog->instrucoes[est[EX].instr].alvo_indice;
            if (alvo < 0 || alvo > prog->qtd_instrucoes) return -1;
            desvio = 1;
        }

  
        if (!desvio && est[ID].tipo == SLOT_INSTR) {
            const Instrucao *dep = &prog->instrucoes[est[ID].instr];
            int origem[2], n = regs_origem(dep, origem);
            int prod_ex = -1, prod_mem = -1, k;

            for (k = 0; k < n; k++) {
                if (escreve_em(prog, est[EX], origem[k]))       prod_ex = est[EX].instr;
                else if (escreve_em(prog, est[MEM], origem[k])) prod_mem = est[MEM].instr;
            }

            if (prod_ex >= 0 || prod_mem >= 0) {
                stall = 1;

                // primeiro ciclo desta espera: registra o hazard 
                if (espera_atual == NULL) {
                    if (res->num_hazards >= MAX_HAZARDS) return -1;
                    espera_atual = &res->hazards[res->num_hazards++];

                    // quem define a espera e o produtor mais recente
                   
                    espera_atual->produtor = (prod_ex >= 0) ? prod_ex : prod_mem;
                    espera_atual->dependente = est[ID].instr;
                    espera_atual->ciclo_inicio = ciclo;
                    espera_atual->alvo = -1;
                    for (k = 0; k < n; k++)
                        if (escreve_em(prog, est[EX], origem[k]) ||
                            escreve_em(prog, est[MEM], origem[k]))
                            espera_atual->registradores[origem[k]] = 1;

                    /* Load-Use: o produtor e um LW logo antes do dependente
                    (ou seja, estava em EX quando a espera comecou) */
                    if (prod_ex >= 0 && prog->instrucoes[prod_ex].opcode == OP_LW)
                        espera_atual->tipo = HZ_LOAD_USE;
                    else
                        espera_atual->tipo = HZ_RAW;
                }

                // conta este ciclo de espera em um contador so
                espera_atual->ciclo_espera++;
                espera_atual->ciclo_fim = ciclo;
                if (espera_atual->tipo == HZ_LOAD_USE) res->ciclos_espera_load_use++;
                else                                   res->ciclos_espera_raw++;

            } else if (espera_atual != NULL) {
          
                saiu_da_espera = 1;
                memcpy(linha->regs_lidos, espera_atual->registradores, 32);
                espera_atual = NULL;
            }
        }

    
        if (desvio) {
            linha->estagio[IF] = celula(est[IF], cel_descarte);
            linha->estagio[ID] = celula(est[ID], cel_descarte);
        } else if (stall) {
            linha->estagio[IF] = celula(est[IF], cel_espera);
            linha->estagio[ID] = celula(est[ID], cel_espera);
        } else {
            linha->estagio[IF] = celula(est[IF], cel_normal);
            linha->estagio[ID] = celula(est[ID], saiu_da_espera ? cel_leitura : cel_normal);
        }
        if (est[EX].tipo == SLOT_BOLHA) {
            linha->estagio[EX].tipo = cel_bolha;
            linha->estagio[EX].instr = -1;
        } else {
            linha->estagio[EX] = celula(est[EX], cel_normal);
        }
        linha->estagio[MEM] = celula(est[MEM], cel_normal);
        linha->estagio[WB]  = celula(est[WB],  cel_normal);

        if (est[WB].tipo == SLOT_INSTR) res->concluidas++;   //chegou em WB
        res->total_ciclos++;

        if (desvio) {
            Hazard *h;
            if (res->num_hazards >= MAX_HAZARDS) return -1;
            h = &res->hazards[res->num_hazards++];
            h->tipo = HZ_CONTROLE;
            h->produtor = est[EX].instr;
            h->dependente = -1;
            h->registradores[prog->instrucoes[est[EX].instr].rs] = 1;
            h->ciclo_inicio = h->ciclo_fim = ciclo;
            h->alvo = prog->instrucoes[est[EX].instr].alvo_indice;
            if (est[ID].tipo == SLOT_INSTR) h->descartadas[h->num_descartadas++] = est[ID].instr;
            if (est[IF].tipo == SLOT_INSTR) h->descartadas[h->num_descartadas++] = est[IF].instr;
            res->descartadas += h->num_descartadas;
            espera_atual = NULL;  
        }

        prox[WB]  = est[MEM];
        prox[MEM] = est[EX];
        if (prox[WB].tipo == SLOT_BOLHA)  prox[WB].tipo = SLOT_VAZIO;    // a bolha
        if (prox[MEM].tipo == SLOT_BOLHA) prox[MEM].tipo = SLOT_VAZIO;   // so aparece em EX 

        if (desvio) {
            prox[EX].tipo = SLOT_VAZIO;  prox[EX].instr = -1;
            prox[ID].tipo = SLOT_VAZIO;  prox[ID].instr = -1;
            pc = prog->instrucoes[est[EX].instr].alvo_indice;   
            prox[IF] = buscar(prog, &pc);
        } else if (stall) {
            prox[EX].tipo = SLOT_BOLHA;  prox[EX].instr = -1;   // bolha em EX 
            prox[ID] = est[ID];                                 // ID parado 
            prox[IF] = est[IF];                                 // IF parado
            res->bolhas++;
        } else {
            prox[EX] = est[ID];
            prox[ID] = est[IF];
            prox[IF] = buscar(prog, &pc);
        }

        memcpy(est, prox, sizeof(est));

        
        for (e = 0; e < 5; e++)
            if (est[e].tipo == SLOT_INSTR) break;
        if (e == 5) break;
    }

    return 0;
}