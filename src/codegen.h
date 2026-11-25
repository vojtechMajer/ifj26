#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ir.h"


/**
 * 
 * @brief vypíše jeden operand v IFJcode26
 * @param out vystupovy subor
 * @param o operand ktorý sa ma vypísat
 */
void operand_print(FILE *out, Operand o);

/**
 * 
 * @brief vypíše jednu 3AC instrukciu ako IFJcode26
 * @param out vystupovy subor
 * @param ins instrukcia ktorsa sa vypise
 */
void gen_instr(FILE *out, Instr *ins);

/**
 * 
 * @brief vypíše celu funkciu 
 * @param out vystupovy subor
 * @param f funkcia ktora sa prelozi
 */
void gen_func(FILE *out, IrFunc *f);

/**
 * 
 * @brief vypíše cely program
 * @param out vystup
 * @param p program, jeho funkcie a pocet funckii
 * @param main_name meno funkcie ktorou program zacina
 */
void gen_program(FILE *out, IrProgram *p, char *main_name);

#endif