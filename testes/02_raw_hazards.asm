# Programa em Assembly MIPS para identificar raw hazards

# Diretivas
.data
.text
.globl main

main:

# Associando um valor inteiro para esses registradores
# li $t3, 1
# li $t4, 3
# li $t5, 2
# li $t6, 5
# li $t7, 9

# Operações de soma e subtração, com o registrador $t0 sendo dependente entre as instruções 1 e 2
I1: add $t0, $t3, $t4
I2: sub $t1, $t0, $t5
I3: add $t2, $t6, $t7

# Resultados esperados: $t0 valendo 4, $t1 valendo 2 e $t2 valendo 14