//RISCV-LC Simulator

#include "sim.h"

void help() {
    printf("--------------------- RISCV LC SIM Help ----------------------\n");
    printf("go             -  run a program till the end                  \n");
    printf("run n          -  execute a program for n instructions        \n");
    printf("mdump low high -  dump memory from low address to high address\n");
    printf("rdump          -  dump the register & bus values              \n");
    printf("?/h            -  display the help menu                       \n");
    printf("quit           -  exit the simulator                        \n\n");
}

void init_memory() {
    int i;
    for (i = 0; i < BYTES_IN_MEM; i++)
        MEMORY[i] = 0;
}

void load_program(char *program_filename) {
    FILE *prog;
    int i, word, program_base;

    prog = fopen(program_filename, "r");
    if (prog == NULL) {
        error("cannot open file %s\n", program_filename);
    }

    program_base = CODE_BASE_ADDR;
    i = 0;
    while (fscanf(prog, "%x\n", &word) != EOF) {
        if (program_base + i >= BYTES_IN_MEM) {
            error("program file %s is too long to fit in memory at the address: %x\n",
                  program_filename, i);
        }
        MEMORY[program_base + i] = MASK7_0(word);
        MEMORY[program_base + i + 1] = MASK15_8(word);
        MEMORY[program_base + i + 2] = MASK23_16(word);
        MEMORY[program_base + i + 3] = MASK31_24(word);
        i += 4;
    }

    if (CURRENT_LATCHES.PC == 0)
        CURRENT_LATCHES.PC = CODE_BASE_ADDR;

    info("read %d words (%d bytes) from program into memory.\n\n", i / 4, i);
    fclose(prog);
}

void initialize(char *program_filename, int num_prog_files) {
    int i;
    init_memory();
    for (i = 0; i < num_prog_files; i++) {
        load_program(program_filename);
        while(*program_filename++ != '\0');
    }
    NEXT_LATCHES = CURRENT_LATCHES;
    RUN_BIT = true;
}

void mdump(FILE *dumpsim_file, int start, int stop) {
    int address;
    printf("\nmemory content [0x%08x..0x%08x]:\n", start, stop);
    printf("-------------------------------------\n");
    for (address = start; address <= stop; address += 4)
        printf("  0x%08x (%d) : 0x%02x%02x%02x%02x\n",
               address, address,
               MEMORY[address + 3], MEMORY[address + 2],
               MEMORY[address + 1], MEMORY[address]);
    printf("\n");

    fprintf(dumpsim_file, "\nmemory content [0x%08x..0x%08x]:\n", start, stop);
    fprintf(dumpsim_file, "-------------------------------------\n");
    for (address = start; address <= stop; address += 4)
        fprintf(dumpsim_file, " 0x%08x (%d) : 0x%02x%02x%02x%02x\n",
                address, address,
                MEMORY[address + 3], MEMORY[address + 2],
                MEMORY[address + 1], MEMORY[address]);
    fprintf(dumpsim_file, "\n");
}

void rdump(FILE *dumpsim_file) {
    int k;
    printf("\ncurrent register/bus values:\n");
    printf("-------------------------------------\n");
    printf("instruction count: %d\n", INSTRUCTION_COUNT);
    printf("PC               : 0x%08x\n", CURRENT_LATCHES.PC);
    printf("registers:\n");
    for (k = 0; k < NUM_RISCV_LC_REGS; k++)
        printf("%s\t[x%d]:\t0x%08x\n", regs[k], k, CURRENT_LATCHES.REGS[k]);
    printf("\n");

    fprintf(dumpsim_file, "\ncurrent register/bus values:\n");
    fprintf(dumpsim_file, "-------------------------------------\n");
    fprintf(dumpsim_file, "instruction count: %d\n", INSTRUCTION_COUNT);
    fprintf(dumpsim_file, "PC               : 0x%08x\n", CURRENT_LATCHES.PC);
    fprintf(dumpsim_file, "registers:\n");
    for (k = 0; k < NUM_RISCV_LC_REGS; k++)
        fprintf(dumpsim_file, "%s\t[x%d]:\t0x%08x\n", regs[k], k, CURRENT_LATCHES.REGS[k]);
    fprintf(dumpsim_file, "\n");
}

void get_command(FILE *dumpsim_file) {
    char buffer[20];
    int start, stop, cycles;

    printf("RISCV LC SIM > ");
    scanf("%s", buffer);
    printf("\n");

    switch(buffer[0]) {
        case 'G': case 'g':
            go();
            break;
        case 'M': case 'm':
            scanf("%i %i", &start, &stop);
            mdump(dumpsim_file, start, stop);
            break;
        case '?': case 'h': case 'H':
            help();
            break;
        case 'Q': case 'q':
            printf("bye.\n");
            exit(EXIT_SUCCESS);
        case 'R': case 'r':
            if (buffer[1] == 'd' || buffer[1] == 'D')
                rdump(dumpsim_file);
            else {
                scanf("%d", &cycles);
                run(cycles);
            }
            break;
        default:
            printf("invalid command\n");
            break;
    }
}

void cycle() {
    handle_instruction();
    CURRENT_LATCHES = NEXT_LATCHES;
    INSTRUCTION_COUNT++;
}

void go() {
    if (RUN_BIT == false) {
        error("RISCV LC cannot simulate, and the simulator is halted.\n\n");
        return;
    }
    info("simulating...\n\n");
    while (CURRENT_LATCHES.PC != TRAPVEC_BASE_ADDR)
        cycle();
    RUN_BIT = false;
    info("RISCV LC is halted.\n\n");
}

void run(int num_cycles) {
    int i;
    if (RUN_BIT == false) {
        error("RISCV LC cannot simulate, and the simulator is halted.\n\n");
        return;
    }
    info("simulating for %d cycles...\n\n", num_cycles);
    for (i = 0; i < num_cycles; i++) {
        if (CURRENT_LATCHES.PC == TRAPVEC_BASE_ADDR) {
            RUN_BIT = false;
            info("RISCV LC is halted.\n\n");
            break;
        }
        cycle();
    }
}

int read_mem(int start_addr) {
    if (start_addr % 2 || start_addr >= BYTES_IN_MEM)
        error("read the un-aligned address, or the address is out of boundary.\n");
    return (MEMORY[start_addr + 3] << 24) +
           (MEMORY[start_addr + 2] << 16) +
           (MEMORY[start_addr + 1] << 8) +
           MEMORY[start_addr];
}

int sext(int imm, int width) {
    if (imm >> (width - 1)) {
        return (0xFFFFFFFF & imm) | (0xFFFFFFFF << width);
    }
    return imm;
}

void handle_addi(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] + imm12;
}

void handle_slli(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    unsigned int shamt = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] << shamt;
}

void handle_xori(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] ^ imm12;
}

void handle_srli(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    unsigned int shamt = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = (unsigned int)CURRENT_LATCHES.REGS[rs1] >> shamt;
}

void handle_srai(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    unsigned int shamt = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] >> shamt;
}

void handle_ori(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] | imm12;
}

void handle_andi(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] & imm12;
}

void handle_lui(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst);
    unsigned int imm20 = MASK31_12(cur_inst);
    NEXT_LATCHES.REGS[rd] = imm20 << 12;
}

void handle_add(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst),
		rs1 = MASK19_15(cur_inst),
        rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] + CURRENT_LATCHES.REGS[rs2];
}

void handle_sub(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] - CURRENT_LATCHES.REGS[rs2];
}

void handle_sll(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] << (CURRENT_LATCHES.REGS[rs2] & 0x1F);
}

void handle_xor(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] ^ CURRENT_LATCHES.REGS[rs2];
}

void handle_srl(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = (unsigned int)CURRENT_LATCHES.REGS[rs1] >> (CURRENT_LATCHES.REGS[rs2] & 0x1F);
}

void handle_sra(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] >> (CURRENT_LATCHES.REGS[rs2] & 0x1F);
}

void handle_or(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] | CURRENT_LATCHES.REGS[rs2];
}

void handle_and(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.REGS[rs1] & CURRENT_LATCHES.REGS[rs2];
}

void handle_jalr(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.PC + 4;
    NEXT_LATCHES.PC = (CURRENT_LATCHES.REGS[rs1] + imm12) & ~1;
}

void handle_jal(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst);
    int imm20 = (MASK31(cur_inst) << 20) | (MASK19_12(cur_inst) << 12) |
                (MASK20(cur_inst) << 11) | (MASK30_21(cur_inst) << 1);
    imm20 = sext(imm20, 21);
    NEXT_LATCHES.REGS[rd] = CURRENT_LATCHES.PC + 4;
    NEXT_LATCHES.PC = CURRENT_LATCHES.PC + imm20;
}

void handle_beq(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = (MASK31(cur_inst) << 12) + \
            (MASK7(cur_inst) << 11) + \
            (MASK30_25(cur_inst) << 5) + \
            (MASK11_8(cur_inst) << 1);
    if (CURRENT_LATCHES.REGS[rs1] == CURRENT_LATCHES.REGS[rs2])
        NEXT_LATCHES.PC = sext(imm12, 12) + CURRENT_LATCHES.PC;
}

void handle_bne(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = (MASK31(cur_inst) << 12) | (MASK7(cur_inst) << 11) |
                (MASK30_25(cur_inst) << 5) | (MASK11_8(cur_inst) << 1);
    if (CURRENT_LATCHES.REGS[rs1] != CURRENT_LATCHES.REGS[rs2])
        NEXT_LATCHES.PC = CURRENT_LATCHES.PC + sext(imm12, 13);
}

void handle_blt(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = (MASK31(cur_inst) << 12) | (MASK7(cur_inst) << 11) |
                (MASK30_25(cur_inst) << 5) | (MASK11_8(cur_inst) << 1);
    if ((int)CURRENT_LATCHES.REGS[rs1] < (int)CURRENT_LATCHES.REGS[rs2])
        NEXT_LATCHES.PC = CURRENT_LATCHES.PC + sext(imm12, 13);
}

void handle_bge(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = (MASK31(cur_inst) << 12) | (MASK7(cur_inst) << 11) |
                (MASK30_25(cur_inst) << 5) | (MASK11_8(cur_inst) << 1);
    if ((int)CURRENT_LATCHES.REGS[rs1] >= (int)CURRENT_LATCHES.REGS[rs2])
        NEXT_LATCHES.PC = CURRENT_LATCHES.PC + sext(imm12, 13);
}

void handle_lb(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = MASK31_20(cur_inst);
    NEXT_LATCHES.REGS[rd] = sext(MASK7_0(MEMORY[sext(imm12, 12) + CURRENT_LATCHES.REGS[rs1]]), 8);
}

void handle_lh(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    int addr = CURRENT_LATCHES.REGS[rs1] + imm12;
    NEXT_LATCHES.REGS[rd] = sext((MEMORY[addr + 1] << 8) | MEMORY[addr], 16);
}

void handle_lw(unsigned int cur_inst) {
    unsigned int rd = MASK11_7(cur_inst), rs1 = MASK19_15(cur_inst);
    int imm12 = sext(MASK31_20(cur_inst), 12);
    NEXT_LATCHES.REGS[rd] = read_mem(CURRENT_LATCHES.REGS[rs1] + imm12);
}

void handle_sb(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = sext((MASK31_25(cur_inst) << 5) | MASK11_7(cur_inst), 12);
    int addr = CURRENT_LATCHES.REGS[rs1] + imm12;
    MEMORY[addr] = MASK7_0(CURRENT_LATCHES.REGS[rs2]);
}

void handle_sh(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = sext((MASK31_25(cur_inst) << 5) | MASK11_7(cur_inst), 12);
    int addr = CURRENT_LATCHES.REGS[rs1] + imm12;
    MEMORY[addr] = MASK7_0(CURRENT_LATCHES.REGS[rs2]);
    MEMORY[addr + 1] = MASK15_8(CURRENT_LATCHES.REGS[rs2]);
}

void handle_sw(unsigned int cur_inst) {
    unsigned int rs1 = MASK19_15(cur_inst), rs2 = MASK24_20(cur_inst);
    int imm12 = sext((MASK31_25(cur_inst) << 5) | MASK11_7(cur_inst), 12);
    int addr = CURRENT_LATCHES.REGS[rs1] + imm12;
    MEMORY[addr] = MASK7_0(CURRENT_LATCHES.REGS[rs2]);
    MEMORY[addr + 1] = MASK15_8(CURRENT_LATCHES.REGS[rs2]);
    MEMORY[addr + 2] = MASK23_16(CURRENT_LATCHES.REGS[rs2]);
    MEMORY[addr + 3] = MASK31_24(CURRENT_LATCHES.REGS[rs2]);
}

void handle_halt(unsigned int cur_inst) {
    unsigned int s0 = 8;
    NEXT_LATCHES.REGS[s0] = CURRENT_LATCHES.PC;
    NEXT_LATCHES.PC = TRAPVEC_BASE_ADDR;
}

void handle_instruction() {
    unsigned int cur_inst = read_mem(CURRENT_LATCHES.PC);
    unsigned int opcode = MASK6_0(cur_inst), funct3 = MASK14_12(cur_inst);
    unsigned int funct7 = MASK31_25(cur_inst);
    info("cur_inst = 0x%08x\n", cur_inst);

    CURRENT_LATCHES.REGS[0] = 0;
    NEXT_LATCHES = CURRENT_LATCHES;
    NEXT_LATCHES.PC = CURRENT_LATCHES.PC + 4;

    switch(opcode) {
        case 0x13:  // Integer Register-Immediate Instructions
            switch(funct3) {
                case 0: handle_addi(cur_inst); break;
                case 1: handle_slli(cur_inst); break;
                case 4: handle_xori(cur_inst); break;
                case 5:
                    if (MASK31_25(cur_inst) == 0)
                        handle_srli(cur_inst);
                    else
                        handle_srai(cur_inst);
                    break;
                case 6: handle_ori(cur_inst); break;
                case 7: handle_andi(cur_inst); break;
                default: error("unknown funct3 0x%x for opcode 0x13\n", funct3);
            }
            break;
        case 0x37:  // LUI
            handle_lui(cur_inst);
            break;
        case 0x33:  // Integer Register-Register Instructions
            switch(funct3) {
                case 0:
                    if (funct7 == 0) handle_add(cur_inst);
                    else if (funct7 == 0x20) handle_sub(cur_inst);
                    break;
                case 1: handle_sll(cur_inst); break;
                case 4: handle_xor(cur_inst); break;
                case 5:
                    if (funct7 == 0) handle_srl(cur_inst);
                    else if (funct7 == 0x20) handle_sra(cur_inst);
                    break;
                case 6: handle_or(cur_inst); break;
                case 7: handle_and(cur_inst); break;
                default: error("unknown funct3 0x%x for opcode 0x33\n", funct3);
            }
            break;
        case 0x67:  // JALR
            if (funct3 == 0) handle_jalr(cur_inst);
            break;
        case 0x6F:  // JAL
            handle_jal(cur_inst);
            break;
        case 0x63:  // Branch Instructions
            switch(funct3) {
                case 0: handle_beq(cur_inst); break;
                case 1: handle_bne(cur_inst); break;
                case 4: handle_blt(cur_inst); break;
                case 5: handle_bge(cur_inst); break;
                default: error("unknown funct3 0x%x for opcode 0x63\n", funct3);
            }
            break;
        case 0x03:  // Load Instructions
            switch(funct3) {
                case 0: handle_lb(cur_inst); break;
                case 1: handle_lh(cur_inst); break;
                case 2: handle_lw(cur_inst); break;
                default: error("unknown funct3 0x%x for opcode 0x03\n", funct3);
            }
            break;
        case 0x23:  // Store Instructions
            switch(funct3) {
                case 0: handle_sb(cur_inst); break;
                case 1: handle_sh(cur_inst); break;
                case 2: handle_sw(cur_inst); break;
                default: error("unknown funct3 0x%x for opcode 0x23\n", funct3);
            }
            break;
        case 0x7F:  // HALT
            if (funct3 == 0x07) handle_halt(cur_inst);
            else error("unknown opcode 0x%08x is captured.\n", cur_inst);
            break;
        default:
            error("unknown opcode 0x%08x is captured.\n", cur_inst);
    }
}

int main(int argc, char *argv[]) {
    FILE *dumpsim_file = fopen("dumpsim", "w");
    if (dumpsim_file == NULL) {
        error("cannot open dumpsim file\n");
    }

    if (argc != 2) {
        error("Usage: %s <*.bin>\n", argv[0]);
    }

    info("Welcome to the RISCV LC Simulator\n\n");
    initialize(argv[1], argc - 1);

    while (1)
        get_command(dumpsim_file);

    fclose(dumpsim_file);
    return 0;
}