# Programa em Assembly MIPS para identificar hazards de controle

# Diretivas
.data
.text
.globl main

main:

# Associando um valor inteiro para esses registradores
# li $t3, 1
# li $t4, 3
# li $t5, 2
# li $t6, 1
# li $t7, 3
# li $t8, 3

# Operações de soma e subtração, com o branch desviando incondicionalmente (já que 0 sempre é igual a zero)
I1: beq $zero, $zero, ALVO
I2: add $t0, $t3, $t4 
I3: sub $t1, $t5, $t6
ALVO: 
I4: add $t2, $t7, $t8 

# Resultados esperados (sem o branch): $t0 valendo 4, $t1 valendo 1 e $t2 valendo 6
# Resultados esperados (com o branch incondicional): $t0 vazio, $t1 vazio e $t2 valendo 6