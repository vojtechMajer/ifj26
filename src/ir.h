#ifndef IR_H
#define IR_H

#include <stdint.h>
#include <stdbool.h>


typedef enum {
    OPR_NONE,
    OPR_VAR,                             // premenná
    OPR_TEMP,                            // dočasná premenná
    OPR_INT,
    OPR_FLOAT,
    OPR_STR,
    OPR_BOOL,
    OPR_NIL,
    OPR_LABEL,                           // návěští
    OPR_FUNC                             // funkcia
} OperandKind;


/**
 * 
 * @brief jeden operand instrukcie
 * 
 * kind urcuje druh operandu z union v
 */
typedef struct {
    OperandKind kind;
    union {
        int64_t i;
        double  f;
        int     b;                       // bool
        const char *s;
        int     id;                      // temp/návěští
    } v;
    int scope_id;                        // premenné
} Operand;

typedef enum {
    I_MOVE,                              // priradenie
    I_ADD, I_SUB, I_MUL, I_DIV, I_IDIV,  // operacie
    I_INT2FLOAT,                         // int->double
    I_CONCAT,                            // string+string
    I_LT, I_GT, I_LE, I_GE, I_EQ, I_NE,  // less/greater than, less/greater equal than, equal/not equal
    I_NOT,                               // !a
    I_LABEL,                             // návěští
    I_JUMP,                              // jump
    I_JUMPIFFALSE,                       // skoč ak neplatí
    I_PUSH_ARG,                          // argument
    I_CALL,                              // zavolanie funkcie
    I_RETURN        
} Opcode;


/**
 * 
 * @brief jedna instrukcia
 * 
 */
typedef struct Instr {
    Opcode op;
    Operand dst;
    Operand a;
    Operand b;
    struct Instr *next;
} Instr;

/**
 * 
 * @brief jedna funkcia
 * 
 */
typedef struct {
    const char *name;     // meno funkcie
    const char **params;  // parametre funckie
    int param_count;      // pocet parametrov
    Instr *head;          // prva instrukcia
    Instr *tail;          // posledna
} IrFunc;

typedef struct {
    IrFunc **funcs;       // pole ukazovatelov na funkcie
    int count;            // pocet funkcii
} IrProgram;

/**
 * 
 * @brief  vytvorenie novej funkcie
 * @param  name meno funkcie
 * @return novo vytvorenú funkciu, NULL pri chybe pamati
 * 
 */
IrFunc *ir_func_new(const char *name);

/**
 * 
 * @brief pridá novú instrukciu na koniec f,    
 * kopiruje mená premennych, retazcov a funkcii
 * @param f funkcia
 * @param op operacia
 * @param dst miesto kde sa ulozi vysledok
 * @param a prvy operand
 * @param b druhy operand
 * @return ptr na novu instrukciu, NULL pri chybe pamati
 */
Instr  *ir_emit(IrFunc *f, Opcode op, Operand dst, Operand a, Operand b);

/**
 * 
 * @brief  prida novy parameter do funkcie, meno parametra sa kopiruje
 * @param  f funkcia
 * @param name nazov parametra
 * @return 0 - parameter sa pridal, 1 - chyba pamate
 * 
 */
int ir_func_add_param(IrFunc *f, const char *name);

/**
 * 
 * @brief  uvolnenie funkcie, instrukcii a parametrov
 * @param  f funkcia
 * 
 */
void    ir_func_free(IrFunc *f);

/**
 * 
 * @brief  vytvory prazdny program
 * @return novy program, NULL pri chybe pamati
 * 
 */
IrProgram *ir_program_new(void);

/**
 * 
 * @brief  prida funkciu na koniec programu
 * @param p program
 * @param f funkcia
 * @return 0 - funckia sa pridala, 1 - chyba pamate
 * 
 */
int ir_program_add_func(IrProgram *p, IrFunc *f);

/**
 * 
 * @brief  uvolni cely program a jeho funkcie
 * @param p program
 * 
 */
void ir_program_free(IrProgram *p);

/**
 * @brief vytvorenie operandy, kazdy vrati hotovy operand svojho druhu
 *
 * opr_none  - prazdne miesto
 * opr_var   - premenna, scope_id rozlisuje dve premenne s rovnakym menom
 * opr_temp  - docasna premenna
 * opr_label - navestie
 * opr_func  - meno funkcie
 */
Operand opr_none(void);                 
Operand opr_int(int64_t value);
Operand opr_float(double value);
Operand opr_bool(bool value);
Operand opr_nil(void);
Operand opr_str(const char *s);
Operand opr_var(const char *name, int scope_id);
Operand opr_temp(int id);
Operand opr_label(int id);
Operand opr_func(const char *name);

/**
 * 
 * @brief  vrati unikatne cislo premennej
 * @return cislo docasnej premennej
 * 
 */
int ir_temp_new(void);

/**
 * 
 * @brief  vrati unikatne cislo navestia
 * @return cislo navestia
 * 
 */
int ir_label_new(void);

#endif