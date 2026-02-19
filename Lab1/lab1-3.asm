.globl _start

.data
array: .word -5, 24, -8, 45, -15, 24, 11, 7, 0, 125 
array_size: .word 10 

.text
_start:
    la s1, array          
    li s2, 0              
    lw s3, array_size     
    addi s3, s3, -1       
    jal ra, quicksort     

    la t0, array          
    lw t1, array_size     
    li t2, 0              

print_loop:
    beq t2, t1, exit      
    lw a0, 0(t0)          
    li a7, 1              
    ecall                 
    li a0, 32             
    li a7, 11             
    ecall                 
    addi t0, t0, 4        
    addi t2, t2, 1        
    j print_loop          

exit:
    li a7, 93             
    li a0, 0              
    ecall                 

quicksort:
    addi sp, sp, -16      
    sw ra, 12(sp)         
    sw s2, 8(sp)          
    sw s3, 4(sp)          

    bge s2, s3, quicksort_end 

    jal ra, partition      
    mv s4, a0             

    lw s2, 8(sp)          
    addi s3, s4, -1       
    jal ra, quicksort      

    addi s2, s4, 1        
    lw s3, 4(sp)          
    jal ra, quicksort      

quicksort_end:
    lw ra, 12(sp)         
    lw s2, 8(sp)          
    lw s3, 4(sp)          
    addi sp, sp, 16       
    jr ra                  

partition:
    addi sp, sp, -16      
    sw ra, 12(sp)         
    sw s2, 8(sp)          
    sw s3, 4(sp)          

    slli t0, s3, 2        
    add t0, s1, t0        
    lw t1, 0(t0)          

    mv t2, s2             
    mv t3, s2             

partition_loop:
    bge t3, s3, partition_end 

    slli t4, t3, 2        
    add t4, s1, t4        
    lw t5, 0(t4)          

    bgt t5, t1, skip_swap 

    slli t6, t2, 2        
    add t6, s1, t6        
    lw t0, 0(t6)          
    sw t5, 0(t6)          
    sw t0, 0(t4)          
    addi t2, t2, 1        

skip_swap:
    addi t3, t3, 1        
    j partition_loop      

partition_end:
    slli t6, t2, 2        
    add t6, s1, t6        
    lw t0, 0(t6)          
    sw t1, 0(t6)          
    slli t4, s3, 2        
    add t4, s1, t4        
    sw t0, 0(t4)          

    mv a0, t2             

    lw ra, 12(sp)         
    lw s2, 8(sp)          
    lw s3, 4(sp)          
    addi sp, sp, 16       
    jr ra