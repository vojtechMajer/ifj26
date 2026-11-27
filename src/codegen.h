#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ir.h"


/**
 * 
 * @brief prints out one operand in IFJcode26
 * @param out output file
 * @param o operand to print
 */
void operand_print(FILE *out, Operand o);

/**
 * 
 * @brief prints one 3AC instruction in IFJcode26
 * @param out output file
 * @param ins instruction to print
 */
void gen_instr(FILE *out, Instr *ins);

/**
 * 
 * @brief prints out whole function
 * @param out output file
 * @param f function to generate code for
 */
void gen_func(FILE *out, IrFunc *f);

/**
 * 
 * @brief prints out whole program
 * @param out output file
 * @param p program, its functions and number of functions
 * @param main_name name of the main function
 */
void gen_program(FILE *out, IrProgram *p, char *main_name);

#endif