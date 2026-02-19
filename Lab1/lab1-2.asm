.globl _start

.data
array1: .word -3, 22, 32, 9, 5, 2, 11, 2, 1, 69 
array1_size: .word 10 

array2: .word 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 
array2_size: .word 10 

.text
_start:
    la t0, array1     
    lw t1, 12(t0)     
    addi s4, t0, 12

    la t2, array1     
    lw t3, array1_size  
    li t4, 0          

    la s0, array2     
    la s1, array2     
    la s2, array2     
    lw s3, array2_size  
    addi s3, s3, -1
    slli s3, s3, 2      
    add s2, s2, s3  
    addi s6,s2,4    

loop:
    beq t4, t3, partition_done  
    beq t2, s4, skip
    lw t5, 0(t2)          
    ble t5, t1, put_left   
    bgt t5, t1, put_right  
    addi t2, t2, 4        
    addi t4, t4, 1        
    j loop          

skip:
    addi t2, t2, 4        
    addi t4, t4, 1        
    j loop

put_left:
    sw t5, 0(s1)          
    addi s1, s1, 4        
    addi t2, t2, 4        
    addi t4, t4, 1        
    j loop          

put_right:
    sw t5, 0(s2)          
    addi s2, s2, -4       
    addi t2, t2, 4        
    addi t4, t4, 1        
    j loop          

partition_done:
    sw t1, 0(s1)          

    la t0, array1
    la s7, array1         
    lw t1, array1_size    
    li t2, 0 
    
assign_loop:
     beq s0,s6,print_loop
     lw s5,0(s0)             
     sw s5,0(s7) 
     addi s0,s0,4
     addi s7,s7,4  
     j assign_loop
                                           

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