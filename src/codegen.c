/**
 * @file codegen.c
 * @author Idris Hradecký
 * @brief code generation
 * 
 */

#include "codegen.h"
#include <string.h>
#include <stdio.h>

#define MAX_SEEN 256

static void emit1(FILE *out, char *name, Operand d) //emit1-3 - helper functions for gen_instr
{
    fprintf(out, "%s ", name);
    operand_print(out, d);
    fprintf(out, "\n");
}


static void emit2(FILE *out, char *name, Operand d, Operand a)
{
    fprintf(out, "%s ", name);
    operand_print(out, d);
    fprintf(out, " ");
    operand_print(out, a);
    fprintf(out, "\n");
}

static void emit3(FILE *out, char *name, Operand d, Operand a, Operand b)
{
    fprintf(out, "%s ", name);
    operand_print(out, d);
    fprintf(out, " ");
    operand_print(out, a);
    fprintf(out, " ");
    operand_print(out, b);
    fprintf(out, "\n");
}

static bool is_builtin(const char *name)         // helper function for OPR_FUNC, checks whether the function is a built-in one
{
    static char *names[] = {"print", "readLine", "readInt", "readDouble", "toStr", "toInt", "readBoolean", "strLength", "subStr", "ord", "chr"};
    for(int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++)
    {
        if(strcmp(name, names[i]) == 0)
        {
            return true;
        }
    }

    return false;
}

static void gen_builtins_readLine(FILE *out)
{
    fprintf(out, "LABEL $readLine\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@s\n");
    fprintf(out, "DEFVAR LF@t\n");
    fprintf(out, "READ LF@s string\n");
    fprintf(out, "TYPE LF@t LF@s\n");
    fprintf(out, "JUMPIFNEQ $readLine$end LF@t string@nil\n");
    fprintf(out, "MOVE LF@s string@\n");
    fprintf(out, "LABEL $readLine$end\n");
    fprintf(out, "MOVE GF@%%ret LF@s\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_print(FILE *out)
{
    fprintf(out, "LABEL $print\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@v\n");
    fprintf(out, "DEFVAR LF@t\n");
    fprintf(out, "POPS LF@v\n");
    fprintf(out, "TYPE LF@t LF@v\n");
    fprintf(out, "JUMPIFEQ $print$unit LF@t string@nil\n");
    fprintf(out, "WRITE LF@v\n");
    fprintf(out, "JUMP $print$end\n");
    fprintf(out, "LABEL $print$unit\n");
    fprintf(out, "WRITE string@()\n");
    fprintf(out, "LABEL $print$end\n");
    fprintf(out, "MOVE GF@%%ret nil@nil\n");
    fprintf(out, "POPFRAME\nRETURN\n");
}

static void gen_builtins_readInt(FILE *out)
{
    fprintf(out, "LABEL $readInt\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@i\n");
    fprintf(out, "DEFVAR LF@t\n");
    fprintf(out, "READ LF@i int\n");
    fprintf(out, "TYPE LF@t LF@i\n");
    fprintf(out, "JUMPIFNEQ $readInt$end LF@t string@nil\n");
    fprintf(out, "MOVE LF@i int@0\n");
    fprintf(out, "LABEL $readInt$end\n");
    fprintf(out, "MOVE GF@%%ret LF@i\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_readDouble(FILE *out)
{
    fprintf(out, "LABEL $readDouble\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@f\n");
    fprintf(out, "DEFVAR LF@t\n");
    fprintf(out, "READ LF@f float\n");
    fprintf(out, "TYPE LF@t LF@f\n");
    fprintf(out, "JUMPIFNEQ $readDouble$end LF@t string@nil\n");
    fprintf(out, "MOVE LF@f float@0x0p+0\n");
    fprintf(out, "LABEL $readDouble$end\n");
    fprintf(out, "MOVE GF@%%ret LF@f\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_readBoolean(FILE *out)
{
    fprintf(out, "LABEL $readBoolean\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@b\n");
    fprintf(out, "DEFVAR LF@t\n");
    fprintf(out, "READ LF@b bool\n");
    fprintf(out, "TYPE LF@t LF@b\n");
    fprintf(out, "JUMPIFNEQ $readBoolean$end LF@t string@nil\n");
    fprintf(out, "MOVE LF@b bool@false\n");
    fprintf(out, "LABEL $readBoolean$end\n");
    fprintf(out, "MOVE GF@%%ret LF@b\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_strLength(FILE *out)
{
    fprintf(out, "LABEL $strLength\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@a\n");
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@a\n");
    fprintf(out, "STRLEN LF@r LF@a\n");
    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_toInt(FILE *out)
{
    fprintf(out, "LABEL $toInt\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@a\n");
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@a\n");
    fprintf(out, "FLOAT2INT LF@r LF@a\n");
    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_chr(FILE *out)
{
    fprintf(out, "LABEL $chr\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@a\n");
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@a\n");
    fprintf(out, "INT2CHAR LF@r LF@a\n");
    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_toStr(FILE *out)
{
    fprintf(out, "LABEL $toStr\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@a\n");
    fprintf(out, "DEFVAR LF@t\n");                        // type
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@a\n");
    fprintf(out, "TYPE LF@t LF@a\n");
    fprintf(out, "JUMPIFEQ $toStr$int LF@t string@int\n");
    fprintf(out, "JUMPIFEQ $toStr$float LF@t string@float\n");
    fprintf(out, "JUMPIFEQ $toStr$nil LF@t string@nil\n");
    fprintf(out, "JUMPIFEQ $toStr$bool LF@t string@bool\n");
    fprintf(out, "MOVE LF@r LF@a\n");
    fprintf(out, "JUMP $toStr$end\n");

    fprintf(out, "LABEL $toStr$int\n");
    fprintf(out, "INT2STR LF@r LF@a\n");
    fprintf(out, "JUMP $toStr$end\n");

    fprintf(out, "LABEL $toStr$float\n");
    fprintf(out, "FLOAT2STR LF@r LF@a\n");
    fprintf(out, "JUMP $toStr$end\n");

    fprintf(out, "LABEL $toStr$nil\n");
    fprintf(out, "MOVE LF@r string@()\n");
    fprintf(out, "JUMP $toStr$end\n");

    fprintf(out, "LABEL $toStr$bool\n");
    fprintf(out, "MOVE LF@r string@false\n");
    fprintf(out, "JUMPIFEQ $toStr$end LF@a bool@false\n");
    fprintf(out, "MOVE LF@r string@true\n");
    fprintf(out, "LABEL $toStr$end\n");

    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_ord(FILE *out)
{
    fprintf(out, "LABEL $ord\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@s\n");
    fprintf(out, "DEFVAR LF@i\n");
    fprintf(out, "DEFVAR LF@len\n");
    fprintf(out, "DEFVAR LF@c\n");
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@s\n");
    fprintf(out, "POPS LF@i\n");
    fprintf(out, "MOVE LF@r int@-1\n");
    fprintf(out, "STRLEN LF@len LF@s\n");
    fprintf(out, "LT LF@c LF@i int@0\n");
    fprintf(out, "JUMPIFEQ $ord$end LF@c bool@true\n");
    fprintf(out, "LT LF@c LF@i LF@len\n");
    fprintf(out, "JUMPIFEQ $ord$end LF@c bool@false\n");
    fprintf(out, "STRI2INT LF@r LF@s LF@i\n");
    fprintf(out, "LABEL $ord$end\n");
    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

static void gen_builtins_subStr(FILE *out)
{
    fprintf(out, "LABEL $subStr\n");
    fprintf(out, "CREATEFRAME\n");
    fprintf(out, "PUSHFRAME\n");
    fprintf(out, "DEFVAR LF@s\n");
    fprintf(out, "DEFVAR LF@start\n");
    fprintf(out, "DEFVAR LF@end\n");
    fprintf(out, "DEFVAR LF@len\n");
    fprintf(out, "DEFVAR LF@c\n");
    fprintf(out, "DEFVAR LF@i\n");
    fprintf(out, "DEFVAR LF@ch\n");
    fprintf(out, "DEFVAR LF@r\n");
    fprintf(out, "POPS LF@s\n");
    fprintf(out, "POPS LF@start\n");
    fprintf(out, "POPS LF@end\n");
    fprintf(out, "STRLEN LF@len LF@s\n");
    fprintf(out, "LT LF@c LF@start int@0\n");                   // start < 0
    fprintf(out, "JUMPIFEQ $subStr$err LF@c bool@true\n");
    fprintf(out, "LT LF@c LF@end int@0\n");                     // end < 0
    fprintf(out, "JUMPIFEQ $subStr$err LF@c bool@true\n");
    fprintf(out, "GT LF@c LF@start LF@end\n");                  // start > end
    fprintf(out, "JUMPIFEQ $subStr$err LF@c bool@true\n");
    fprintf(out, "LT LF@c LF@start LF@len\n");                  // start >= len
    fprintf(out, "JUMPIFEQ $subStr$err LF@c bool@false\n");
    fprintf(out, "GT LF@c LF@end LF@len\n");                    // end > len
    fprintf(out, "JUMPIFEQ $subStr$err LF@c bool@true\n");
    fprintf(out, "MOVE LF@r string@\n");
    fprintf(out, "MOVE LF@i LF@start\n");
    fprintf(out, "LABEL $subStr$loop\n");
    fprintf(out, "LT LF@c LF@i LF@end\n");
    fprintf(out, "JUMPIFEQ $subStr$done LF@c bool@false\n");
    fprintf(out, "GETCHAR LF@ch LF@s LF@i\n");
    fprintf(out, "CONCAT LF@r LF@r LF@ch\n");
    fprintf(out, "ADD LF@i LF@i int@1\n");                    
    fprintf(out, "JUMP $subStr$loop\n");
    fprintf(out, "LABEL $subStr$err\n");
    fprintf(out, "EXIT int@40\n");

    fprintf(out, "LABEL $subStr$done\n");
    fprintf(out, "MOVE GF@%%ret LF@r\n");
    fprintf(out, "POPFRAME\n");
    fprintf(out, "RETURN\n");
}

void operand_print(FILE *out, Operand o)
{
    switch (o.kind)
    {
        case OPR_INT:
            fprintf(out, "int@%lld", (long long)o.v.i); 
            break;
        case OPR_FLOAT:
            fprintf(out, "float@%a", o.v.f);
            break;
        case OPR_BOOL:
            fprintf(out, "bool@%s", o.v.b ? "true" : "false");
            break;
        case OPR_NIL:
            fprintf(out, "nil@nil");
            break;
        case OPR_TEMP:
            fprintf(out, "LF@$t%d", o.v.id);
            break;
        case OPR_LABEL:
            fprintf(out, "$L%d", o.v.id);
            break;
        case OPR_NONE:
            break;
        case OPR_STR:                                                               // escape sequence loop
            fprintf(out, "string@");
            for (const unsigned char *p = (const unsigned char *)o.v.s; *p; p++)    // goes through each character
            {
                if (*p <= 32 ||                                                     // control characters and space
                    *p == 35 ||                                                     // "#" comment
                    *p == 92)                                                       // "\" 
                {
                    fprintf(out, "\\%03d", *p);                                     // prints as 3-digit decimal
                } else                                                              // e.g. 32(space) -> \032
                {
                    fputc(*p, out);
                }
            }
            break;
        case OPR_VAR:
            fprintf(out, "LF@%s$%d", o.v.s, o.scope_id);
            break;
        case OPR_FUNC:
            if(is_builtin(o.v.s))
            {
                fprintf(out, "$");
            }
            fprintf(out, "%s", o.v.s);
            break;
        default:
            break;
    }
}

typedef struct {                                                    // tracks defined variables to avoid duplicates
    OperandKind kind;
    int id;
    const char *name;
    int scope_id;
} Seen;

static void def_once(FILE *out, Operand o, Seen *seen, int *count)  // define once
{
    if(o.kind != OPR_VAR && o.kind != OPR_TEMP)
    {
        return;
    }
    for(int i = 0; i < *count; i++)
    {
        if(seen[i].kind != o.kind)
        {
            continue;
        }
        if (o.kind == OPR_TEMP && seen[i].id == o.v.id)
        {
            return;
        }
        if(o.kind == OPR_VAR &&                         // operand is a variable from program
           strcmp(o.v.s, seen[i].name) == 0 &&          // same name
           o.scope_id == seen[i].scope_id)              // same scope_id
        {
            return;
        }

    }
    if (*count >= MAX_SEEN)
    {
        return;
    }

    seen[*count].kind = o.kind;
    if(o.kind == OPR_TEMP)
    {
        seen[*count].id = o.v.id;
    } else
    {
            seen[*count].name = o.v.s;
            seen[*count].scope_id = o.scope_id;
    }
    (*count)++;

    emit1(out, "DEFVAR", o);
}

void gen_instr(FILE *out, Instr *ins)
{
    switch (ins->op)
    {
        case  I_MOVE:
            emit2(out, "MOVE", ins->dst, ins->a);
            break;
        //----------OPERATIONS-----------
        case  I_ADD:
            emit3(out, "ADD", ins->dst, ins->a, ins->b);
            break;

        case  I_SUB:
            emit3(out, "SUB", ins->dst, ins->a, ins->b);
            break;

        case  I_MUL:
            emit3(out, "MUL", ins->dst, ins->a, ins->b);
            break;

        case  I_DIV:
            emit3(out, "DIV", ins->dst, ins->a, ins->b);
            break;

        case  I_IDIV:
            emit3(out, "IDIV", ins->dst, ins->a, ins->b);
            break;

        case  I_CONCAT:
            emit3(out, "CONCAT", ins->dst, ins->a, ins->b);
            break;
        //----------COMPARISONS-----------
        case  I_LT:
            emit3(out, "LT", ins->dst, ins->a, ins->b);
            break;

        case  I_GT:
            emit3(out, "GT", ins->dst, ins->a, ins->b);
            break;

        case  I_EQ:
            emit3(out, "EQ", ins->dst, ins->a, ins->b);
            break;

        case  I_LE:
            emit3(out, "GT", ins->dst, ins->a, ins->b);
            emit2(out, "NOT", ins->dst, ins->dst);
            break;

        case  I_GE:
            emit3(out, "LT", ins->dst, ins->a, ins->b);
            emit2(out, "NOT", ins->dst, ins->dst);
            break;

        case  I_NE:
            emit3(out, "EQ", ins->dst, ins->a, ins->b);
            emit2(out, "NOT", ins->dst, ins->dst);
            break;

        case  I_INT2FLOAT:
            emit2(out, "INT2FLOAT", ins->dst, ins->a);
            break;
        
        case  I_JUMPIFFALSE:
            fprintf(out, "JUMPIFEQ ");
            operand_print(out, ins->dst);
            fprintf(out, " ");
            operand_print(out, ins->a);
            fprintf(out, " bool@false\n");
            break;
        
        case  I_JUMPIFTRUE:
            fprintf(out, "JUMPIFEQ ");
            operand_print(out, ins->dst);
            fprintf(out, " ");
            operand_print(out, ins->a);
            fprintf(out, " bool@true\n");
            break;
        
        case  I_NOT:
            emit2(out, "NOT", ins->dst, ins->a);
            break;
        
        case  I_AND:
            emit3(out, "AND", ins->dst, ins->a, ins->b);
            break;
        
        case  I_OR:
            emit3(out, "OR", ins->dst, ins->a, ins->b);
            break;

        case  I_LABEL:
            emit1(out, "LABEL", ins->dst);
            break;
        case  I_JUMP:
            emit1(out, "JUMP", ins->dst);
            break;
        
        case  I_PUSH_ARG:
            fprintf(out, "PUSHS ");
            operand_print(out, ins->a);
            fprintf(out, "\n");
            break;
        case  I_CALL:
            fprintf(out, "CALL ");
            operand_print(out, ins->a);
            fprintf(out, "\n");
            if(ins->dst.kind != OPR_NONE)
            {
                fprintf(out, "MOVE ");
                operand_print(out, ins->dst);
                fprintf(out, " GF@%%ret\n");
            }
            break;
        case  I_RETURN:
            if (ins->a.kind != OPR_NONE)
            {
                fprintf(out, "MOVE GF@%%ret ");
                operand_print(out, ins->a);
                fprintf(out, "\n");
            }
            fprintf(out, "POPFRAME\nRETURN\n");
            break;
        
        case I_EXIT:
            emit1(out, "EXIT", ins->a);
            break;
        
        default:
            fprintf(stderr, "codegen: unknown opcode %d\n", ins->op);
            break;
    }
}

static void gen_builtins(FILE *out)
{
    gen_builtins_print(out);

    gen_builtins_readLine(out);

    gen_builtins_readInt(out);

    gen_builtins_readDouble(out);
    
    gen_builtins_readBoolean(out);

    gen_builtins_strLength(out);

    gen_builtins_toInt(out);

    gen_builtins_chr(out);

    gen_builtins_toStr(out);

    gen_builtins_ord(out);
    
    gen_builtins_subStr(out);
}

void gen_func(FILE *out, IrFunc *f)
{
    fprintf(out, "LABEL %s\n", f->name);
    fprintf(out, "CREATEFRAME\nPUSHFRAME\n");                       // creates local frame LF

    Seen seen[MAX_SEEN];                                            // already defined variables
    int count = 0;

    for (int i = 0; i < f->param_count; i++)
    {
        def_once(out, opr_var(f->params[i], 1), seen, &count);
    }
    for (int i = 0; i < f->param_count; i++)
    {
        emit1(out, "POPS", opr_var(f->params[i], 1));
    }

    for (Instr *i = f->head; i != NULL; i = i->next)
    {
        def_once(out, i->dst, seen, &count);
        def_once(out, i->a, seen, &count);
        def_once(out, i->b, seen, &count);
    }
    for (Instr *i = f->head; i != NULL; i = i->next)
    {
        gen_instr(out, i);
    }

    if (f->tail == NULL || f->tail->op != I_RETURN)
    {
        fprintf(out, "MOVE GF@%%ret nil@nil\n");
        fprintf(out, "POPFRAME\nRETURN\n");
    }
}

void gen_program(FILE *out, IrProgram *p, char *main_name)
{
    fprintf(out, ".IFJcode26\n");
    fprintf(out, "DEFVAR GF@%%ret\n");
    fprintf(out, "CALL %s\n", main_name);
    fprintf(out, "EXIT int@0\n");

    for (int i = 0; i < p->count; i++)
    {
        gen_func(out, p->funcs[i]);
    }

    gen_builtins(out);
}
