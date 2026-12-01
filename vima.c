#include "vima.h"
#include "./vasm/lexer.h"
#include "./vasm/parser.h"
#include "./vasm/generatebytes.h"
#include "./assembly.h"
#include "./symbol_table.h"



void print_flags(Machine *machine){
    printf("++++++++++++Flags++++++++++++\n");
    printf("ZERO FLAG\t%d\n",flag_is_set(machine,FLAG_Z));
    printf("CARRY FLAG\t%d\n",flag_is_set(machine,FLAG_C));
    printf("NEGATIVE FLAG\t%d\n",flag_is_set(machine,FLAG_N));
    printf("Overflow FLAG\t%d\n",flag_is_set(machine,FLAG_V));
    printf("+++++++++++++++++++++++++++++\n\n");


}

void print_stack(Machine *machine){
    printf("---------BOTTOM OF STACK------------\n");
    for (int i = 0; i < machine->sp; i++){
        printf("%i#\t%lu\n",i+1,machine->stack[i]);
    }
    printf("-----------TOP OF STACK----------\n");
}

/* void write_program_to_file(char *file_path){
    FILE *file  = fopen(file_path,"wb");

    if (file == NULL){
        fprintf(stderr, "ERROR: Could not write to file %s\n",file_path);
        exit(1);
    }

    fwrite(program,sizeof(program[0]),PROGRAM_SIZE,file);

    fclose(file);

}*/


/* This functions reads instructions in bytes from a file.
 * The bytes instuctions are then run in the virtual machine */
void read_program_from_file(Machine *machine,char *file_path){
    FILE  *file = fopen(file_path,"rb");
    if (file == NULL){
        fprintf(stderr, "ERROR: Could not read from file %s\n",file_path);
        exit(1);
    }

    Instruction *instruction = malloc(sizeof(Instruction) * MAX_INSTRUCTION_SIZE);

    fseek(file,0,SEEK_END);
    int length = ftell(file);
    fseek(file,0,SEEK_SET);

    fread(instruction,sizeof(Instruction),length / sizeof(Instruction),file);

    machine->program_size = length / sizeof(Instruction); // 8 is size of each instruction
    machine->instructions = instruction;

    fclose(file);

}
void run_instruction(Machine *machine,SYMBOL_TABLE *symbol_table){
    int reg;
    int jmp;
    for (int ip = 0; ip < machine->program_size; ip++){
            switch (machine->instructions[ip].op) {
                case OP_PUSH:
                    if (machine->instructions[ip].operand[0].operandtype == OPERAND_IMMEDIATE)
                        push(machine,machine->instructions[ip].operand[0].imed);
                    else if (machine->instructions[ip].operand[0].operandtype == OPERAND_REGISTER){
                        reg = machine->instructions[ip].operand[0].reg;
                        push(machine,machine->regs[reg]);
                    }
                    break;
                case OP_POP:
                    reg = machine->instructions[ip].operand[0].reg;
                    machine->regs[reg] = pop(machine);
                    break;
                case OP_MOV:
                    reg = machine->instructions[ip].operand[0].reg;
                    if (machine->instructions[ip].operand[1].operandtype == OPERAND_IMMEDIATE){
                        uint64_t value = machine->instructions[ip].operand[1].imed;
                        mov(machine,reg,value);
                    } else if(machine->instructions[ip].operand[1].operandtype == OPERAND_REGISTER){
                        int reg_ = machine->instructions[ip].operand[1].reg;
                        machine->regs[reg] = machine->regs[reg_];
                    }

                    break;
                case OP_JMP:
                    jmp = check_for_label(symbol_table,machine->instructions[ip].operand[0].label);
                    if (jmp < 0){
                        fprintf(stderr, "Label %s not defined\n",
                                machine->instructions[ip].operand[0].label);
                        exit(1);
                    }
                    ip = jmp;
                    break;
                case OP_INC:
                    reg = machine->instructions[ip].operand[0].reg;
                    machine->regs[reg] += 1;
                    flag_update_zn(machine,machine->regs[reg]);
                    break;
                case OP_DEC:
                    reg = machine->instructions[ip].operand[0].reg;
                    machine->regs[reg] -= 1;
                    flag_update_zn(machine,machine->regs[reg]);
                    break;
                case OP_JZ:
                    jmp = check_for_label(symbol_table,machine->instructions[ip].operand[0].label);
                    if (flag_is_set(machine,FLAG_Z)){
                        ip = jmp;
                    }
                    break;
                case OP_JNZ:
                    jmp = check_for_label(symbol_table,machine->instructions[ip].operand[0].label);
                    if(!flag_is_set(machine,FLAG_Z)){
                        ip = jmp;
                    }
                    break;
                case OP_CMP:
                    /* calculate the difference btwn dst and src  
                     * Then push it in the stack , we'll acces it later 
                     * This instruction sets the NEGATIVE ,ZERO, Carry , Overflow flags  */
                    int dst_reg = machine->instructions[ip].operand[0].reg;
                    int src_reg = machine->instructions[ip].operand[1].reg;

                    uint64_t a = machine->regs[dst_reg] ;
                    uint64_t b = machine->regs[src_reg] ;
                    uint64_t diff =  a - b; 

                    machine->flags = 0;// cmp clears all flags 
                    flag_update_zn(machine,diff);
                    // Carry : unsigned borrow; If a < b, we borrpowed. 
                    if(a < b ) flag_set(machine,FLAG_C); else flag_clear(machine,FLAG_C);

                    push(machine,diff);
                    // Overflow: sined overflow for subtraction 
                    // (a positive, b negative , result negative) OR vice versa
                    // Formula: ((a^b) & (a^diff)) has sign bit set
                    if ( ((a ^ b) & (a ^ diff)) & (1ULL<< 63)) flag_set(machine,FLAG_V);
                    
                    break;

                case OP_PRINT:
                    break;
                default:
                    break;
            }
        }

}

void print_registers(Machine *machine){
    printf("\n\n");
    printf("############## REGISTERS #################\n");

    for (int i = 0; i < MAX_REGISTERS; i++){
        printf("#\tRegister R%d\tValue: %lu\n",i,machine->regs[i]);
    }
    printf("##########################################");
    printf("\n\n");

}
void get_filename(char *buffer,char *filename){
    int16 length = strlen(filename);

    int i = length;
    for(;filename[i] != '.';i--);

    filename[i] = '\0';

    snprintf(buffer, 32, "%s.vm",filename);

}

int main(int argc,char *argv[]){
    if (argc < 2){
        fprintf(stderr, "Usage: %s <filename> \n",argv[0]);
        exit(1);
    }
    char *in = malloc(sizeof(char) * 32);
    strcpy(in,argv[1]);
    char *out = malloc(sizeof(char) * 32);


    get_filename(out,in);
    free(in);



    Machine *machine = init_machine();


    Token *tokens = lexer(argv[1]);
    print_tokens(tokens);

    (void)machine;

    Parser *p = parser(tokens);
    set_address(p);

    print_instructions(p);
    //
    write_program_to_file(p,out);

    free(p);


    read_program_from_file(machine,out);
    // create symbol table
    SYMBOL_TABLE symbol_table[SIZE_OF_SYMBOL_TABLE] ;
    create_symbol_table(symbol_table,machine);


    run_instruction(machine,symbol_table);

    // printf("Size of Instruction %lu\n",sizeof(Instruction));


    /* Print these for debuggin purposes */
    print_stack(machine);
    print_registers(machine);

    print_flags(machine);

    print_symbol_table(symbol_table);

    free(out);

    return 0;

}
