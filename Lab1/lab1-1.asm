.globl _start

.data
var1: .word 0
var2: .word 0
var3: .word 0
newline: .asciz "\n"

.text
_start:
    li a7, 5
    ecall
    la t0, var1
    sw a0, 0(t0)

    li a7, 5
    ecall
    la t1, var2
    sw a0, 0(t1)

    li a7, 5
    ecall
    la t2, var3
    sw a0, 0(t2)

    lw t3, 0(t0)
    addi t3, t3, 5
    sw t3, 0(t0)

    lw t3, 0(t1)
    slli t3, t3, 2
    sw t3, 0(t1)

    lw t3, 0(t0)
    lw t4, 0(t1)
    add t6, t3, t4
    lw t5, 0(t2)
    add t5, t5, t6
    sw t5, 0(t2)

    lw a0, 0(t0)
    li a7, 1
    ecall

    li a7, 4
    la a0, newline
    ecall

    lw a0, 0(t1)
    li a7, 1
    ecall

    li a7, 4
    la a0, newline
    ecall

    lw a0, 0(t2)
    li a7, 1
    ecall

    li a7, 93
    li a0, 0
    ecall