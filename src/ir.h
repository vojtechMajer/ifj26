#ifndef IR_H
#define IR_H

#include <stdint.h>
#include <stdbool.h>


typedef enum {
    OPR_NONE,
    OPR_VAR,                             // variable
    OPR_TEMP,                            // temporary variable
    OPR_INT,
    OPR_FLOAT,
    OPR_STR,
    OPR_BOOL,
    OPR_NIL,
    OPR_LABEL,                           // label
    OPR_FUNC                             // function
} OperandKind;


/**
 * 
 * @brief one operand of instruction
 * 
 * kind specifies the kind of operand from union v
 */
typedef struct {
    OperandKind kind;
    union {
        int64_t i;
        double  f;
        int     b;                       // bool
        const char *s;
        int     id;                      // for temporary variables/labels
    } v;
    int scope_id;                        // variable id(which block it belongs to)
} Operand;

typedef enum {
    I_MOVE,                              // assign
    I_ADD, I_SUB, I_MUL, I_DIV, I_IDIV,  // operations
    I_INT2FLOAT,                         // int->double
    I_CONCAT,                            // string+string
    I_LT, I_GT, I_LE, I_GE, I_EQ, I_NE,  // less/greater than, less/greater equal than, equal/not equal
    I_NOT,                               // !a
    I_AND,                               // a && b
    I_OR,                                // a || b
    I_LABEL,                             // label
    I_JUMP,                              // jump
    I_JUMPIFFALSE,                       // jump if false
    I_JUMPIFTRUE,                        // jump if true
    I_PUSH_ARG,                          // argument
    I_CALL,                              // function call
    I_RETURN,
    I_EXIT                               // exit
} Opcode;


/**
 * 
 * @brief one instruction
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
 * @brief one function
 * 
 */
typedef struct {
    const char *name;     // function name
    const char **params;  // function parameters
    int param_count;      // parameter count
    Instr *head;          // first instruction
    Instr *tail;          // last instruction (if any was added)
} IrFunc;

typedef struct {
    IrFunc **funcs;       // array of pointers to functions
    int count;            // function count
} IrProgram;

/**
 * 
 * @brief  creation of a new function
 * @param  name name of function
 * @return newly created function, NULL on memory allocation failure
 * 
 */
IrFunc *ir_func_new(const char *name);

/**
 * 
 * @brief adds new instruction at the end of function f    
 * copies names of variables, strings and functions
 * @param f function
 * @param op operation
 * @param dst place where the result is stored
 * @param a first operand
 * @param b second operand
 * @return pointer to the new instruction, NULL on memory allocation failure
 */
Instr  *ir_emit(IrFunc *f, Opcode op, Operand dst, Operand a, Operand b);

/**
 * 
 * @brief  adds a new parameter to a function, name of parameter is copied
 * @param  f function
 * @param name parameter name
 * @return 0 - parameter was added, 1 - memory allocation failure
 * 
 */
int ir_func_add_param(IrFunc *f, const char *name);

/**
 * 
 * @brief  frees a function, its instructions and parameters
 * @param  f function
 * 
 */
void ir_func_free(IrFunc *f);

/**
 * 
 * @brief  creates empty program
 * @return new program, NULL on memory allocation failure
 * 
 */
IrProgram *ir_program_new(void);

/**
 * 
 * @brief  adds function to the end of program p
 * @param p program
 * @param f function
 * @return 0 - function was added, 1 - memory allocation failure
 * 
 */
int ir_program_add_func(IrProgram *p, IrFunc *f);

/**
 * 
 * @brief  frees entire program including functions
 * @param p program
 * 
 */
void ir_program_free(IrProgram *p);

/**
 * @brief creates operands, each returns a created operand of its type
 *
 * opr_none  - unused operand
 * opr_var   - variable, scope_id differentiates between variables with same names
 * opr_temp  - temporary variable
 * opr_label - label
 * opr_func  - function name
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
 * @brief returns unique temporary variable number
 * 
 */
int ir_temp_new(void);

/**
 * 
 * @brief returns unique label number
 * 
 */
int ir_label_new(void);

#endif