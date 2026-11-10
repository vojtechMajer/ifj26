#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ir.h"

void operand_print(FILE *out, Operand o);
void gen_instr(FILE *out, Instr *ins);
void gen_func(FILE *out, IrFunc *f);
void gen_program(FILE *out, IrFunc **funcs, int count, const char *main_name);

#endif