# Programa em Assembly MIPS para identificar load-use hazards

# Diretivas
.data
# variavel: .word 5
.text
.globl main

main:

# Associando um valor inteiro para esses registradores
# la $s0, variavel
# li $t3, 1
# li $t4, 3
# li $t5, 2

# Operações de soma e subtração, com o registrador $t0 sendo dependente entre as instruções 1 e 2
I1: lw $t0, 0($s0)
I2: sub $t1, $t0, $t3 
I3: add $t2, $t4, $t5

# Resultados esperados: $t0 valendo 5, $t1 valendo 4 e $t2 valendo 5