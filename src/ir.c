/**
 * @file ir.c
 * @author Idris Hradecký
 * @brief vnútorná reprezentácia kódu(intermediate representation)
 * 
 */

#include <stdlib.h>
#include <string.h>
#include "ir.h"


IrFunc *ir_func_new(const char *name)
{
    IrFunc *f = malloc(sizeof(IrFunc));
    if(f == NULL)
    {
        return NULL;
    }
    
    size_t len = strlen(name);
    char *copy = malloc(len+1);
    if (copy == NULL)
    {
        free(f);
        return NULL;
    }

    memcpy(copy, name, len+1);
    f->name = copy;
    
    f->head = NULL;
    f->tail = NULL;
    f->params = NULL;
    f->param_count = 0;

    return f;
}

static bool has_str(Operand *o)
{
    return o->kind == OPR_VAR || o->kind == OPR_STR || o->kind == OPR_FUNC;
}

static int copy_operand_str(Operand *o)
{
    if(!has_str(o))
    {
        return 0;
    }

    size_t len = strlen(o->v.s);
    char *copy = malloc(len+1);
    if(copy == NULL)
    {
        return 1;
    }

    memcpy(copy, o->v.s, len+1);
    o->v.s = copy;
    return 0;
}

static void free_str(Operand *o)
{
    if(has_str(o))
    {
        free((char *)o->v.s);
    }
}

Instr *ir_emit(IrFunc *f, Opcode op, Operand dst, Operand a, Operand b)
{
    Instr *ins = malloc(sizeof(Instr));
    if (ins == NULL)
    {
        return NULL;
    }

    ins->op = op;
    ins->dst = dst;
    ins->a = a;
    ins->b = b;

    if(copy_operand_str(&ins->dst) != 0)
    {
        free(ins);
        return NULL;
    }

    if(copy_operand_str(&ins->a) != 0)
    {
        free_str(&ins->dst);
        free(ins);
        return NULL;
    }

    if(copy_operand_str(&ins->b) != 0)
    {
        free_str(&ins->a);
        free_str(&ins->dst);
        free(ins);
        return NULL;
    }

    ins->next = NULL;

    if(f->head == NULL)
    {
        f->head = ins;
        f->tail = ins;
    } else
    {
        f->tail->next = ins;
        f->tail = ins;
    }

    return ins;
}

int ir_func_add_param(IrFunc *f, const char *name)
{
    const char **tmp = realloc(f->params, (f->param_count +1) * sizeof(const char*));
    if(tmp == NULL)
    {
        return 1;
    }
    
    f->params = tmp;

    size_t len = strlen(name);
    char *copy= malloc(len+1);
    if(copy == NULL)
    {
        return 1;
    }
    memcpy(copy, name, len+1);

    f->params[f->param_count] = copy;
    f->param_count++;

    return 0;
}

void ir_func_free(IrFunc *f)
{
    if(f == NULL)
    {
        return;
    }

    Instr *cur = f->head;                // current
    while (cur != NULL)
    {
        Instr *next = cur->next;
        free_str(&cur->dst);
        free_str(&cur->a);
        free_str(&cur->b);
        free(cur);
        cur = next;
    }

    for(int i = 0; i < f->param_count; i++)
    {
        free((char*)f->params[i]);
    }

    free(f->params);
    free((char*)f->name);

    free(f);
}

IrProgram *ir_program_new(void)
{
    IrProgram *p = malloc(sizeof(IrProgram));
    if(p == NULL)
    {
        return NULL;
    }
    
    p->funcs = NULL;
    p->count = 0;

    return p;
}

int ir_program_add_func(IrProgram *p, IrFunc *f)
{
    IrFunc **tmp = realloc(p->funcs, (p->count+1)* sizeof(IrFunc *));
    if(tmp == NULL)
    {
        return 1;
    }
    p->funcs = tmp;
    p->funcs[p->count] = f;
    p->count++;

    return 0;
}

void ir_program_free(IrProgram *p)
{
    if(p == NULL)
    {
        return;
    }
    for(int i = 0; i<p->count;i++)
    {
        ir_func_free(p->funcs[i]);
    }
    free(p->funcs);
    free(p);
}

Operand opr_none(void)
{
    Operand o;
    memset(&o, 0, sizeof(o));             // vynuluje aj scope_id
    o.kind = OPR_NONE;
    return o;
}

Operand opr_int(int64_t value)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_INT;
    o.v.i = value;
    return o;
}

Operand opr_float(double value)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_FLOAT;
    o.v.f = value;
    return o;
}

Operand opr_bool(bool value)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_BOOL;
    o.v.b = value;
    return o;
}

Operand opr_nil(void)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_NIL;
    return o;
}

Operand opr_str(const char *s)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_STR;
    o.v.s = s;
    return o;
}

Operand opr_func(const char *name)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_FUNC;
    o.v.s = name;
    return o;
}

Operand opr_var(const char *name, int scope_id)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_VAR;
    o.v.s = name;
    o.scope_id = scope_id;
    return o;
}

Operand opr_temp(int id)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_TEMP;
    o.v.id = id;
    return o;
}

Operand opr_label(int id)
{
    Operand o;
    memset(&o, 0, sizeof(o));   
    o.kind = OPR_LABEL;
    o.v.id = id;
    return o;
}

static int temp_counter = 0;
static int label_counter = 0;

int ir_temp_new(void)
{
    return ++temp_counter;
}

int ir_label_new(void)
{
    return ++label_counter;
}