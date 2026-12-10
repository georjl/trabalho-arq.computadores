# Programa em Assembly MIPS básico, ou seja, sem ocorrência de hazards

# Diretivas
.data
.text
.globl main

main:

# Associando um valor inteiro para esses registradores
# li $t3, 1
# li $t4, 3
# li $t5, 10
# li $t6, 4
# li $t7, 12
# li $t8, 5

# Operações de soma e subtração independentes entre si
I1: add $t0, $t3, $t4
I2: sub $t1, $t5, $t6
I3: add $t2, $t7, $t8

# Resultados esperados: $t0 valendo 4, $t1 valendo 6 e $t2 valendo 17