/* Parser.c */

#include "parser.h"




OpType opcode_from_name(char *name){
    if (strcmp(name,"push") == 0)
        return OP_PUSH;
    else if (strcmp(name,"pop") == 0)
        return OP_POP;
    else if (strcmp(name,"mov") == 0)
        return OP_MOV;
    else if (strcmp(name,"jmp") == 0)
        return OP_JMP;
    else if (strcmp(name,"dec") == 0)
        return OP_DEC;
    else if (strcmp(name,"inc") == 0)
        return OP_INC;
    else if (strcmp(name,"jz") == 0) 
        return OP_JZ;
    else if(strcmp(name,"jnz") == 0)
        return OP_JNZ;
    else if (strcmp(name,"cmp") == 0)
        return OP_CMP;
    

    return OP_UNKNOWN;

}

void print_operands(Instruction instruction){
    int i = 0;
    while (i < instruction.operand_count){
        switch(instruction.operand[i].operandtype){
            case OPERAND_NONE:
                printf(" ");
                break;
            case OPERAND_IMMEDIATE:
                printf(" Operand Immediate : %lu",instruction.operand[i].imed);
                break;
            case OPERAND_REGISTER:
                printf(" Operand Register : R%d",instruction.operand[i].reg);
                break;
            case OPERAND_MEMORY:
                break;
            case OPERAND_LABEL: 
                printf(" Operand Label : %s",instruction.operand[i].label);
                break;

        }
        i++;
    }
}

void print_instructions(Parser *parser){
    int i = 0;
    while(i < parser->instr_count){
        printf("Opcode : %d Address : %lu",parser->instructions[i].op,parser->instructions[i].address);
        // Print a label with mire information
        if(parser->instructions[i].op == OP_LABEL){
            printf(" Label definition %s",
                    parser->instructions[i].label_name);
        }
        print_operands(parser->instructions[i]);
        printf("\tLine %d\n",parser->instructions[i].line);
        i++;
    }

}

Parser *parser(Token *tokens){
    Parser *parser = malloc(sizeof(Parser));
    parser->instructions = malloc(sizeof(Instruction) * MAX_INSTRUCTIONS);
    parser->instr_count = 0;
    int i = 0;
    int instruction_index = 0;
    while(tokens[i].type != END_OF_TOKENS){
        Instruction *inst = malloc(sizeof(Instruction));
        char *reg = malloc(sizeof(char) * 3);
        switch(tokens[i].type){
            case TYPE_IDENT:
                /*check for a label definition.An identifier followed by a colon  "main:" */
                if (tokens[i + 1].type == TYPE_COLON){
                    inst->op = OP_LABEL;
                    inst->operand[0].operandtype = OPERAND_NONE;
                    strcpy(inst->label_name,tokens[i].value);

                    inst->line = tokens[i].line;
                    inst->operand_count = 0;

                    i += 2;


                }else{

                    OpType type = opcode_from_name(tokens[i].value);
                    if (type == OP_UNKNOWN){ 
                        fprintf(stderr, "Unknown opcode: %s line: %d",tokens[i].value,tokens[i].line);
                        exit(1);
                    }
                    inst->op = type;
                    inst->line = tokens[i].line;

                    // handle a push instruction 
                    if (type == OP_PUSH){
                        if (tokens[i+1].type != TYPE_INT && tokens[i+1].type != TYPE_REG ){
                            fprintf(stderr, "Error : Expected Integer or Register after %s , line %d\n"
                                    ,tokens[i].value,tokens[i].line);
                            exit(1);
                        }
                        if (tokens[i+1].type == TYPE_INT){
                            inst->operand[0].imed = atoi(tokens[i+1].value);
                            inst->operand[0].operandtype = OPERAND_IMMEDIATE;
                        }else if (tokens[i+1].type == TYPE_REG){
                            strcpy(reg,tokens[i + 1].value);
                            inst->operand[0].reg = atoi(reg+1);
                            inst->operand[0].operandtype = OPERAND_REGISTER;

                        }
                        inst->operand_count = 1;

                        i += 2;
                        free(reg);
                    }

                    // handle a pop instruction .. pop goes to a register 
                    else if (type == OP_POP){
                        if (tokens[i+1].type != TYPE_REG){
                            fprintf(stderr, "Error : Expected Register after %s , line %d\n"
                                    ,tokens[i].value,tokens[i].line);
                            exit(1);
                        }
                        /*  Get the text in the type reg; 
                            Take the number part and put it int the operand.reg
                            Current usable registers will be 0-8
                        */
                        strcpy(reg,tokens[i + 1].value);
                        inst->operand[0].reg = atoi(reg+1);
                        inst->operand[0].operandtype = OPERAND_REGISTER;
                        inst->operand_count = 1;

                        i += 2;
                        free(reg);

                    }
                    /* Handle move instruction */
                    else if (type == OP_MOV){
                        // check the next token 
                        if((tokens[i+1].type != TYPE_REG || tokens[i+2].type != TYPE_COMMA) && 
                                (tokens[i+3].type != TYPE_INT || tokens[i+3].type != TYPE_REG)){
                            printf("Invalid arguments for mov instruction line %d\n",
                                    tokens[i].line);
                            exit(1);
                        }
                        /*mov has two operands, well use reg and Immediate
                         * We'll keep in mind that mov has two arguments 
                         * the first is the register 
                         * the second in an Immediate value */
                        strcpy(reg,tokens[i + 1].value);
                        inst->operand[0].reg = atoi(reg+1);
                        inst->operand[0].operandtype = OPERAND_REGISTER;

                        // second operand
                        // case int
                        if (tokens[i+3].type == TYPE_INT ){
                            inst->operand[1].imed = atoi(tokens[i+3].value);
                            inst->operand[1].operandtype = OPERAND_IMMEDIATE;
                        }else{/* case register */
                            strcpy(reg,tokens[i+3].value);
                            inst->operand[1].reg = atoi(reg+1);
                            inst->operand[1].operandtype = OPERAND_REGISTER;

                        }
                        inst->operand_count = 2;
                        
                        i += 4;
                        free(reg);

                    }
                    /*Handle a jump instruction */
                    else if (type == OP_JMP) {
                        /* Assert the next token is an identifier to jump to: */
                        if(tokens[i + 1].type != TYPE_IDENT){
                            fprintf(stderr, "Expected identifier after jmp line %d \n",
                                    tokens[i].line);
                            exit(1);
                        }

                        inst->operand[1].operandtype = OPERAND_LABEL;
                        strcpy(inst->operand[0].label,tokens[i+1].value);
                        inst->operand_count = 1;
                        i += 2;
                    }
                    /*Handle inc instruction */
                    else if(type == OP_INC){
                        /*Assert the next token is a Register */
                        if(tokens[i+1].type != TYPE_REG){
                            fprintf(stderr, "Expected a Register after inc line %d\n",
                                    tokens[i].line);
                            exit(1);
                        }
                        strcpy(reg,tokens[i + 1].value);
                        inst->operand[0].reg = atoi(reg+1);
                        inst->operand[0].operandtype = OPERAND_REGISTER;
                        inst->operand_count = 1;
                        i += 2;
                        free(reg);

                    }
                    /*Handle dec instruction */
                    else if(type == OP_DEC){
                        /*Assert the next token is a Register */
                        if(tokens[i+1].type != TYPE_REG){
                            fprintf(stderr, "Expected a Register after dec line %d\n",
                                    tokens[i].line);
                            exit(1);
                        }
                        strcpy(reg,tokens[i + 1].value);
                        inst->operand[0].reg = atoi(reg+1);
                        inst->operand[0].operandtype = OPERAND_REGISTER;
                        inst->operand_count = 1;
                        i += 2;
                        free(reg);

                    }

                    /* Handle jz instruction */
                    else if (type == OP_JZ){
                        if(tokens[i+1].type != TYPE_IDENT){
                            fprintf(stderr, "Expected a label after jz line %d\n",tokens[i].line);
                            exit(1);
                        }
                        inst->operand[1].operandtype = OPERAND_LABEL;
                        strcpy(inst->operand[0].label,tokens[i+1].value);
                        inst->operand_count = 1;
                        i+=2;
                    }
                    /* Handle jnz */
                    else if (type == OP_JNZ){
                        if(tokens[i+1].type != TYPE_IDENT){
                            fprintf(stderr, "Expected a label after jnz line %d\n",tokens[i].line);
                            exit(1);
                        }
                        inst->operand[1].operandtype = OPERAND_LABEL;
                        strcpy(inst->operand[0].label,tokens[i+1].value);
                        inst->operand_count = 1;
                        i+=2;
                    }
                    /* Handle cmp */
                    else if(type == OP_CMP){
                        if(tokens[i+1].type != TYPE_REG || tokens[i+2].type != TYPE_COMMA ||
                                tokens[i+3].type != TYPE_REG){
                            fprintf(stderr, "Expected a label after jnz line %d\n",tokens[i].line);
                            exit(1);
                        }
                        // first operand 
                        inst->operand[0].operandtype = OPERAND_REGISTER;
                        strcpy(reg,tokens[i + 1].value);
                        inst->operand[0].reg = atoi(reg+1);
                        // second operand 
                        inst->operand[1].operandtype = OPERAND_REGISTER;
                        strcpy(reg,tokens[i + 3].value);
                        inst->operand[1].reg = atoi(reg+1);
                        inst->operand_count = 2;
                        i += 4;
                        free(reg);

                    }





                }
                parser->instructions[instruction_index] = *inst;
                parser->instr_count += 1;
                instruction_index++;
                free(inst);


                break;

            case TYPE_INT:
                break;
            case TYPE_REG:
                break;
            case TYPE_COMMA:
                break;
            case TYPE_COLON:
                break;
            case TYPE_PLUS:
                break;
            case TYPE_MINUS:
                break;
            case END_OF_TOKENS:
                break;
            case TYPE_LBRACKET:
                break;
            case TYPE_RBRACKET:
                break;
            case TYPE_DIRECTIVE:
                break;
            case TYPE_STRING:
                break;

        }


    }

    return parser;

}


/* This functions goes through all instructions in the parser and sets the address */
void set_address(Parser *parser){
    int i = 0;
    while (i < parser->instr_count){
        parser->instructions[i].address = i;
        i++;
    }

}



