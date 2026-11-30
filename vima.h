#ifndef VIMA_H
#define VIMA_H

#include <stdio.h>
#include  <stdlib.h>
#include <string.h>
#include <assert.h>

#include "instruction.h"
#include "./include/types.h"


#define MAX_STACK_SIZE       1024
#define MAX_INSTRUCTION_SIZE 1048576 // (1024*1024) 1MB
#define MAX_REGISTERS           16
#define SIZE_OF_SYMBOL_TABLE       1024


typedef struct {

    /* For now usable registers are from 0-8 
     * I'll expand in case the needs increases*/
    uint64_t regs[MAX_REGISTERS];
    uint64_t stack[MAX_STACK_SIZE];
    int sp;// stack pointer
    int program_size;/* This tells us how many instuctions we have */
    Instruction *instructions;
    uint64_t flags; // V , N , C , Z = 0000 0000 
    /*
     * uint64_t pc; // program counter
     * uint64_t fp; frame pointer
     uint64_t flags 
     * uint64_t heap_ptr 
     * int running;
     * int haltcode ;
     *
     * */
}Machine;

// flags
#define FLAG_Z (1UL << 0) // Zero flag
#define FLAG_C (1UL << 1) // Carry flag
#define FLAG_N (1UL << 2) // Negative flag
#define FLAG_V (1UL << 3) // Overflow flag

static inline void flag_set(Machine *machine,uint64_t flag) { 
    machine->flags |= flag;
}
static inline void flag_clear(Machine *machine,uint64_t flag){
    machine->flags &= ~flag;
}
static inline bool flag_is_set(Machine *machine,uint64_t flag){
    return (machine->flags & flag) != 0 ;
}
static  inline void flag_update_zn(Machine *machine,uint64_t result){
    if (result == 0) {
        flag_set(machine,FLAG_Z);
    }
    else flag_clear(machine,FLAG_Z);

    if (result & (1UL << 63)) {
        flag_set(machine, FLAG_N);
    }
    else flag_clear(machine,FLAG_N);
}


Machine *init_machine();
int main(int,char**);


#endif // VIMA_H
