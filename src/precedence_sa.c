/**
 * @file precedence_sa.c
 * @author Vojtěch Majer
 * @brief precedence syntax analysis for expressions
 *
 */

#include "precedence_sa.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

// The contents of this variable were filled using AI, consult the bottom of the
// file for details
static const Precedence_Table_Element_t precedence_table[PT_COUNT][PT_COUNT] = {
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER,
     PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY,
     PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER},
    {PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_EMPTY, PTE_EMPTY,
     PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EQUAL, PTE_EMPTY},
    {PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER,
     PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_EMPTY, PTE_EMPTY,
     PTE_GREATER, PTE_GREATER},
    {PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER,
     PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_SUCCESS}};

bool psa_is_numeric_type(sym_type_t type) {
  return type == INT || type == DOUBLE || type == ANY;
}

sym_type_t psa_eval_expression_type(Token_Type_t op, sym_type_t left_type,
                                    sym_type_t right_type) {
  switch (op) {

  // check if both sides are NUMERIC or STRING
  case PLUS_TOKEN:
    if (left_type == STRING || right_type == STRING) {
      if ((left_type == STRING || left_type == ANY) &&
          (right_type == STRING || right_type == ANY)) {
        return STRING;
      }
      return FAILED;
    }
  case MINUS_TOKEN:
  case MULTIPLICATION_TOKEN:
  case DIVISION_TOKEN:
    if (!psa_is_numeric_type(left_type) || !psa_is_numeric_type(right_type))
      return FAILED;
    if (left_type == ANY || right_type == ANY)
      return ANY;
    if (left_type == DOUBLE || right_type == DOUBLE)
      return DOUBLE;
    return INT;

  case LESS_THAN_TOKEN:
  case MORE_THAN_TOKEN:
  case LESS_THAN_EQUALS_TOKEN:
  case MORE_THAN_EQUALS_TOKEN:
    // int relace int -> return bool
    if (((psa_is_numeric_type(left_type) && psa_is_numeric_type(right_type)) ||
         (left_type == STRING && right_type == STRING)))
      return BOOL;
    return FAILED;

  case EQUALS_TOKEN:
  case NOT_EQUALS_TOKEN:
    if ((psa_is_numeric_type(left_type) && psa_is_numeric_type(right_type)) ||
        (left_type == STRING && right_type == STRING) ||
        (left_type == BOOL && right_type == BOOL) ||
        (left_type == UNIT && right_type == UNIT)) {
      return BOOL;
    } else
      return FAILED;
    return FAILED;

  case AND_TOKEN:
  case OR_TOKEN:
    if ((left_type == BOOL || left_type == ANY) &&
        (right_type == BOOL || right_type == ANY)) {
      return BOOL;
    }
    return FAILED;

  default:
    return FAILED;
  }
}

int psa_error_cleanup(Stack_t *stack, Token_t *curr_token) {
  token_free(*curr_token);
  curr_token->type = INVALID_TOKEN;
  psa_stack_free(stack);
  return -1;
}

int psa_stack_push(Stack_t *stack, Stack_Item_t item, Return_Code_t *code) {
  if (stack->top >= PSA_STACK_CAPACITY) {
    *code = INTERNAL_ERR;
    return -1;
  }

  stack->data[stack->top++] = item;
  return 0;
}

void psa_stack_init(Stack_t *stack, Return_Code_t *code) {
  stack->top = 0;
  psa_stack_push(stack, (Stack_Item_t){.symbol_type = PSA_DOLLAR}, code);
}

int psa_stack_top(Stack_t *stack) {
  for (int i = stack->top - 1; i >= 0; i--) {
    if (stack->data[i].symbol_type == PSA_TERMINAL ||
        stack->data[i].symbol_type == PSA_DOLLAR) {
      return i;
    }
  }
  return -1;
}

void psa_stack_free(Stack_t *stack) {
  for (int i = 0; i < stack->top; i++) {
    if (stack->data[i].symbol_type == PSA_TERMINAL) {
      token_free(stack->data[i].data.token);
    } else if (stack->data[i].symbol_type == PSA_NON_TERMINAL) {
      psa_operand_free(&stack->data[i].data.non_terminal.resulting_operand);
    }
  }
  stack->top = 0;
}

int psa_insert_handle_start(Stack_t *stack, int terminal_index,
                            Return_Code_t *code) {
  if (stack->top >= PSA_STACK_CAPACITY || terminal_index < 0 ||
      terminal_index >= stack->top) {
    *code = INTERNAL_ERR;
    return -1;
  }

  // there can only be one non terminal E above terminal
  if (terminal_index + 1 < stack->top)
    stack->data[terminal_index + 2] =
        stack->data[terminal_index + 1]; // shift nonterminal above terminal by
                                         // 1 to make space for <
  //     * insert '<' here (terminal_index+1)
  //     | * terminal_index + 2
  //     | |
  // E +   E      |Handle: * 3 |
  stack->data[terminal_index + 1].symbol_type = PSA_HANDLE_START;
  stack->top++;
  return 0;
}

int psa_reduce(Stack_t *stack, sym_table_t *sym_table, Return_Code_t *code,
               Parser_t *parser) {
  int expression_start_index = -1;
  // find first < start of expression
  for (int i = stack->top - 1; i >= 0; i--) {
    if (stack->data[i].symbol_type == PSA_HANDLE_START) {
      expression_start_index = i;
      break;
    }
  }
  // < not found
  if (expression_start_index == -1) {
    *code = SYNTAX_ERR;
    return -1;
  }

  // reduction size
  // 0 1 2 3 4
  // < E + E > -> 3 = (4-1) - 0
  int reduction_size = (stack->top - 1) - expression_start_index;

  // type of non-terminal E e.g. 4 + 4 -> E(INT) + E(INT) -> E(INT)
  sym_type_t result_type = FAILED;
  Operand result_operand = opr_none();

  if (reduction_size == 1) {
    // Pravidlo: E -> id | int | double | string | () | bool
    Stack_Item_t *operand_sym = &stack->data[expression_start_index + 1];
    if (operand_sym->symbol_type != PSA_TERMINAL) {
      *code = SYNTAX_ERR;
      return -1;
    }

    switch (operand_sym->data.token.type) {
    case INTEGER_TOKEN:
      result_type = INT;
      result_operand = opr_int(operand_sym->data.token.data.integer);
      break;

    case DOUBLE_TOKEN:
      result_type = DOUBLE;
      result_operand = opr_float(operand_sym->data.token.data.real);
      break;

    case UNIT_TOKEN:
      result_type = UNIT;
      result_operand = opr_nil();
      break;

    case STRING_TOKEN:
      result_type = STRING;
      result_operand = opr_str(operand_sym->data.token.data.string.data);
      break;

    case IDENTIFIER_TOKEN: {
      char *id_name = operand_sym->data.token.data.string.data;
      if (id_name == NULL) {
        *code = INTERNAL_ERR;
        return -1;
      }

      unsigned int key_bool = sym_lookup(sym_table, id_name);
      int bool_lit;
      if ((bool_lit = psa_is_bool_literal(sym_table, key_bool)) >= 1) {
        result_type = BOOL;
        result_operand = opr_bool(bool_lit == 1);
        token_free(operand_sym->data.token);
        operand_sym->data.token.data.string.data = NULL;
        operand_sym->data.token.type = INVALID_TOKEN;
        break;
      }

      unsigned int var_scope;
      // search in scope but also returns variables scope id, to create var
      // (opr_var)
      unsigned int key_id =
          find_sym_in_scope_i(parser, sym_table, id_name, &var_scope);
      if (!is_key_valid(sym_table, key_id)) {
        *code = UNDEFINED_ERR;
        return -1;
      } // Undeclared identificator

      if (sym_get_arg_count(sym_table, key_id) != -1) {
        *code = LEX_ERR;
        return -1;
      } // identifier is in fact a function with missing ()
      if (!sym_get_initilized(sym_table, key_id)) {
        *code = UNDEFINED_ERR;
        return -1;
      } // uninitialized variable

      result_type = sym_get_type_t(sym_table, key_id);
      if (result_type == FAILED) {
        *code = TYPE_ERR;
        return -1;
      }

      result_operand =
          opr_var(operand_sym->data.token.data.string.data, var_scope);
      break;
    }

    default: {
      *code = SYNTAX_ERR;
      return -1;
    }
    }
  } else if (reduction_size == 2) {
    // Rule: E -> -E | !E
    Stack_Item_t *operation_sym =
        &stack->data[expression_start_index + 1]; // operation ! or -
    Stack_Item_t *operand_sym =
        &stack->data[expression_start_index + 2]; // operand

    if (operation_sym->symbol_type != PSA_TERMINAL ||
        operand_sym->symbol_type != PSA_NON_TERMINAL) {
      *code = SYNTAX_ERR;
      return -1;
    }

    sym_type_t operand_type = operand_sym->data.non_terminal.expr_type;
    Operand op_a = operand_sym->data.non_terminal.resulting_operand;

    if (operation_sym->data.token.type == MINUS_TOKEN) {
      // Operand is numeric
      if (!psa_is_numeric_type(operand_type)) {
        *code = TYPE_ERR;
        return -1;
      }
      result_type = operand_type;
      result_operand = opr_temp(ir_temp_new());

      Operand zero = (operand_type == DOUBLE) ? opr_float(0.0) : opr_int(0);
      ir_emit(parser->current_func, I_SUB, result_operand, zero, op_a);

      psa_operand_free(&op_a);
    } else if (operation_sym->data.token.type == NOT_TOKEN) {
      // Operand is BOOL or ANY
      if (operand_type != BOOL && operand_type != ANY) {
        *code = TYPE_ERR;
        return -1;
      }
      result_type = BOOL;
      result_operand = opr_temp(ir_temp_new());
      ir_emit(parser->current_func, I_NOT, result_operand, op_a, opr_none());
      psa_operand_free(&op_a);
    } else {
      *code = SYNTAX_ERR;
      return -1;
    }
  } else if (reduction_size == 3) {
    //           || E op E          ||  ( E )
    // symbol 1. || non-terminal E  ||  (
    // symbol 2. || op terminal     ||  non terminal E
    // symbol 3. || non-terminal E  ||  )
    Stack_Item_t *first_sym = &stack->data[expression_start_index + 1];
    Stack_Item_t *second_sym = &stack->data[expression_start_index + 2];
    Stack_Item_t *third_sym = &stack->data[expression_start_index + 3];

    if (first_sym->symbol_type == PSA_TERMINAL &&
        first_sym->data.token.type == OPENING_BRACE_TOKEN &&
        second_sym->symbol_type == PSA_NON_TERMINAL &&
        third_sym->symbol_type == PSA_TERMINAL &&
        third_sym->data.token.type == CLOSING_BRACE_TOKEN) {
      // Rule: E -> ( E )
      result_type = second_sym->data.non_terminal.expr_type;
      result_operand = second_sym->data.non_terminal.resulting_operand;

    } else if (first_sym->symbol_type == PSA_NON_TERMINAL &&
               second_sym->symbol_type == PSA_TERMINAL &&
               third_sym->symbol_type == PSA_NON_TERMINAL) {
      // Rule: E -> E op E
      PT_Index_t op_index = psa_token_to_ptable_index(
          &second_sym->data.token, parser, sym_table, false, 1);
      if (op_index < PT_AND || op_index > PT_NEQ || op_index == PT_UNARY_NOT) {
        *code = SYNTAX_ERR;
        return -1;
      }

      sym_type_t left_type = first_sym->data.non_terminal.expr_type;
      sym_type_t right_type = third_sym->data.non_terminal.expr_type;
      Token_Type_t operand_token = second_sym->data.token.type;

      result_type =
          psa_eval_expression_type(operand_token, left_type, right_type);
      if (result_type == FAILED) {
        *code = TYPE_ERR;
        return -1;
      }

      Operand operand_a = first_sym->data.non_terminal.resulting_operand;
      Operand operand_b = third_sym->data.non_terminal.resulting_operand;

      // convert from INT to DOUBLE or otherway around
      if (left_type == INT && right_type == DOUBLE) {
        Operand conv = opr_temp(ir_temp_new());
        ir_emit(parser->current_func, I_INT2FLOAT, conv, operand_a, opr_none());
        psa_operand_free(&operand_a);
        operand_a = conv;
      } else if (left_type == DOUBLE && right_type == INT) {
        Operand conv = opr_temp(ir_temp_new());
        ir_emit(parser->current_func, I_INT2FLOAT, conv, operand_b, opr_none());
        psa_operand_free(&operand_b);
        operand_b = conv;
      }

      result_operand = opr_temp(ir_temp_new());

      switch (operand_token) {
      case PLUS_TOKEN:
        ir_emit(parser->current_func,
                (result_type == STRING) ? I_CONCAT : I_ADD, result_operand,
                operand_a, operand_b);
        break;
      case MINUS_TOKEN:
        ir_emit(parser->current_func, I_SUB, result_operand, operand_a,
                operand_b);
        break;
      case MULTIPLICATION_TOKEN:
        ir_emit(parser->current_func, I_MUL, result_operand, operand_a,
                operand_b);
        break;
      case DIVISION_TOKEN:
        ir_emit(parser->current_func, (result_type == INT) ? I_IDIV : I_DIV,
                result_operand, operand_a, operand_b);
        break;
      case LESS_THAN_TOKEN:
        ir_emit(parser->current_func, I_LT, result_operand, operand_a,
                operand_b);
        break;
      case MORE_THAN_TOKEN:
        ir_emit(parser->current_func, I_GT, result_operand, operand_a,
                operand_b);
        break;
      case LESS_THAN_EQUALS_TOKEN:
        ir_emit(parser->current_func, I_LE, result_operand, operand_a,
                operand_b);
        break;
      case MORE_THAN_EQUALS_TOKEN:
        ir_emit(parser->current_func, I_GE, result_operand, operand_a,
                operand_b);
        break;
      case EQUALS_TOKEN:
        ir_emit(parser->current_func, I_EQ, result_operand, operand_a,
                operand_b);
        break;
      case NOT_EQUALS_TOKEN:
        ir_emit(parser->current_func, I_NE, result_operand, operand_a,
                operand_b);
        break;
      case AND_TOKEN: {
        int false_lbl = ir_label_new();
        int end_lbl = ir_label_new();
        ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(false_lbl),
                operand_a, opr_none());
        ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(false_lbl),
                operand_b, opr_none());
        ir_emit(parser->current_func, I_MOVE, result_operand, opr_bool(true),
                opr_none());
        ir_emit(parser->current_func, I_JUMP, opr_label(end_lbl), opr_none(),
                opr_none());
        ir_emit(parser->current_func, I_LABEL, opr_label(false_lbl), opr_none(),
                opr_none());
        ir_emit(parser->current_func, I_MOVE, result_operand, opr_bool(false),
                opr_none());
        ir_emit(parser->current_func, I_LABEL, opr_label(end_lbl), opr_none(),
                opr_none());
        break;
      }
      case OR_TOKEN: {
        int check_b_lbl = ir_label_new();
        int false_lbl = ir_label_new();
        int end_lbl = ir_label_new();
        ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(check_b_lbl),
                operand_a, opr_none());
        ir_emit(parser->current_func, I_MOVE, result_operand, opr_bool(true),
                opr_none());
        ir_emit(parser->current_func, I_JUMP, opr_label(end_lbl), opr_none(),
                opr_none());
        ir_emit(parser->current_func, I_LABEL, opr_label(check_b_lbl),
                opr_none(), opr_none());
        ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(false_lbl),
                operand_b, opr_none());
        ir_emit(parser->current_func, I_MOVE, result_operand, opr_bool(true),
                opr_none());
        ir_emit(parser->current_func, I_JUMP, opr_label(end_lbl), opr_none(),
                opr_none());
        ir_emit(parser->current_func, I_LABEL, opr_label(false_lbl), opr_none(),
                opr_none());
        ir_emit(parser->current_func, I_MOVE, result_operand, opr_bool(false),
                opr_none());
        ir_emit(parser->current_func, I_LABEL, opr_label(end_lbl), opr_none(),
                opr_none());
        break;
      }
      default:
        psa_operand_free(&operand_a);
        psa_operand_free(&operand_b);
        *code = SYNTAX_ERR;
        return -1;
      }

      psa_operand_free(&operand_a);
      psa_operand_free(&operand_b);

    } else {
      *code = SYNTAX_ERR;
      return -1;
    }
  } else {
    *code = SYNTAX_ERR;
    return -1;
  }

  stack->top = expression_start_index;
  return psa_stack_push(
      stack,
      (Stack_Item_t){.symbol_type = PSA_NON_TERMINAL,
                     .data.non_terminal.expr_type = result_type,
                     .data.non_terminal.resulting_operand = result_operand},
      code);
}

PT_Index_t psa_token_to_ptable_index(const Token_t *token, Parser_t *parser,
                                     sym_table_t *sym_table, bool is_unary,
                                     int open_braces_count) {
  if (open_braces_count == 0 && token->first_on_line)
    return PT_DOLLAR;
  switch (token->type) {
  case PLUS_TOKEN:
    return PT_ADD;
  case MINUS_TOKEN:
    return is_unary ? PT_UNARY_NEG : PT_SUB;
  case MULTIPLICATION_TOKEN:
    return PT_MUL;
  case DIVISION_TOKEN:
    return PT_DIV;
  case LESS_THAN_TOKEN:
    return PT_LT;
  case MORE_THAN_TOKEN:
    return PT_GT;
  case LESS_THAN_EQUALS_TOKEN:
    return PT_LE;
  case MORE_THAN_EQUALS_TOKEN:
    return PT_GE;
  case EQUALS_TOKEN:
    return PT_EQ;
  case NOT_EQUALS_TOKEN:
    return PT_NEQ;
  case OPENING_BRACE_TOKEN:
    return PT_OPENING_BRACE;
  case AND_TOKEN:
    return PT_AND;
  case OR_TOKEN:
    return PT_OR;
  case NOT_TOKEN:
    return PT_UNARY_NOT;
  case CLOSING_BRACE_TOKEN:
    return (open_braces_count > 0) ? PT_CLOSING_BRACE : PT_DOLLAR;

  case IDENTIFIER_TOKEN: {
    // If keyword ends expression
    unsigned int key = sym_lookup(sym_table, token->data.string.data);
    // token is identifier but not true or false then error
    // 4+4 + if -> end expression
    if (is_key_valid(sym_table, key) &&
        sym_get_type_t(sym_table, key) == KEYWORD &&
        psa_is_bool_literal(sym_table, key) == -1) {
      return PT_DOLLAR; // end of expression
    }
    return PT_OPERAND;
    break;
  }

  case INTEGER_TOKEN:
  case DOUBLE_TOKEN:
  case STRING_TOKEN:
  case UNIT_TOKEN:
    return PT_OPERAND;

  default:
    return PT_DOLLAR;
  }
}

int psa(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table,
        sym_type_t *type, Operand *result_operand, FILE *input_stream) {

  if (parser == NULL || data_buff == NULL || sym_table == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return -1;
  }

  while (parser->current_token.type == COMMENT_SPACE_TOKEN) {
    if (!advance_token(parser, data_buff, input_stream)) {
      return -1;
    }
  }

  Stack_t stack;
  psa_stack_init(&stack, &parser->return_code);

  // counts braces
  int open_braces_count = 0;

  while (true) {
    if (parser->current_token.type == INVALID_TOKEN ||
        parser->current_token.type == MEMORY_ERROR) {
      set_parser_return_code(parser,
                             (parser->current_token.type == MEMORY_ERROR)
                                 ? INTERNAL_ERR
                                 : LEX_ERR);
      return psa_error_cleanup(&stack, &parser->current_token);
    }

    int top_terminal_index = psa_stack_top(&stack);
    if (top_terminal_index == -1)
    {
      set_parser_return_code(parser, INTERNAL_ERR);
      return psa_error_cleanup(&stack, &parser->current_token);
    }

    Stack_Item_t top_terminal = stack.data[top_terminal_index];
    // if after '<' then unary
    // <-E> unary
    // <E-E> binary
    bool is_stack_term_unary =
        (top_terminal_index == 0) ||
        (stack.data[top_terminal_index - 1].symbol_type == PSA_HANDLE_START);

    PT_Index_t row =
        (top_terminal.symbol_type == PSA_DOLLAR)
            ? PT_DOLLAR
            : psa_token_to_ptable_index(&top_terminal.data.token, parser,
                                        sym_table, is_stack_term_unary, 1);

    // if top symbol is terminal then its binary
    // ''-E then unary | 'E'- then binary
    bool is_curr_token_unary =
        stack.data[stack.top - 1].symbol_type != PSA_NON_TERMINAL;

    PT_Index_t col =
        psa_token_to_ptable_index(&parser->current_token, parser, sym_table,
                                  is_curr_token_unary, open_braces_count);

    switch (precedence_table[row][col]) {
    case PTE_EQUAL:
      if (col == PT_CLOSING_BRACE)
        open_braces_count--;

      if (psa_stack_push(&stack,
                         (Stack_Item_t){.symbol_type = PSA_TERMINAL,
                                        .data.token = parser->current_token},
                         &parser->return_code) == -1) {
        parser->return_code = INTERNAL_ERR;
        return psa_error_cleanup(&stack, &parser->current_token);
      }
      ADVANCE_TOKEN_PSA();
      break;

    // reduce function call and insert <
    case PTE_LESSER: {
      // reduces function call directly to E
      int reduced_succesfully = psa_reduce_function(
          parser, sym_table, data_buff, &stack, input_stream);
      if (reduced_succesfully == -1)
        return -1;
      if (reduced_succesfully == 1) {
        break;
      }

      // insert <
      if (psa_insert_handle_start(&stack, top_terminal_index,
                                  &parser->return_code) == -1)
        return psa_error_cleanup(&stack, &parser->current_token);

      if (col == PT_OPENING_BRACE)
        open_braces_count++;

      if (psa_stack_push(&stack,
                         (Stack_Item_t){.symbol_type = PSA_TERMINAL,
                                        .data.token = parser->current_token},
                         &parser->return_code) == -1) {
        parser->return_code = INTERNAL_ERR;
        return psa_error_cleanup(&stack, &parser->current_token);
      }
      ADVANCE_TOKEN_PSA();
      break;
    }

    // REDUCE expression
    case PTE_GREATER:
      if (psa_reduce(&stack, sym_table, &parser->return_code, parser) < 0)
        return psa_error_cleanup(&stack, &parser->current_token);
      break;

    // VALID expression
    case PTE_SUCCESS:
      if (stack.top == 2 && stack.data[1].symbol_type == PSA_NON_TERMINAL) {
        if (type != NULL) {
          *type = stack.data[1].data.non_terminal.expr_type;
        }

        if (result_operand != NULL) {
          *result_operand = stack.data[1].data.non_terminal.resulting_operand;
        } else {
          psa_operand_free(&stack.data[1].data.non_terminal.resulting_operand);
        }
        stack.data[1].data.non_terminal.resulting_operand.kind = OPR_NONE;

        psa_stack_free(&stack);
        return 0;
      }
      set_parser_return_code(parser, SYNTAX_ERR);
      return psa_error_cleanup(&stack, &parser->current_token);

    case PTE_EMPTY:
    default:
      set_parser_return_code(parser, SYNTAX_ERR);
      return psa_error_cleanup(&stack, &parser->current_token);
    }
  }
}

int psa_reduce_function(Parser_t *parser, sym_table_t *sym_table,
                        Data_buff_t *data_buff, Stack_t *stack,
                        FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN &&
      parser->current_token.data.string.data != NULL) {
    unsigned int fn_key =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (is_key_valid(sym_table, fn_key) &&
        sym_get_arg_count(sym_table, fn_key) >= 0) {
      // there mustn be non terminal before func expression
      // E asd(67) -- missing operator
      if (stack->data[stack->top - 1].symbol_type == PSA_NON_TERMINAL) {
        set_parser_return_code(parser, SYNTAX_ERR);
        return psa_error_cleanup(stack, &parser->current_token);
      }

      sym_type_t func_ret_type = UNSET;
      Operand func_res_opr = opr_none();
      if (psa_parse_and_emit_function_call(parser, data_buff, sym_table,
                                           &func_res_opr, input_stream,
                                           &func_ret_type) == -1) {
        return psa_error_cleanup(stack, &parser->current_token);
      }

      if (psa_stack_push(
              stack,
              (Stack_Item_t){.symbol_type = PSA_NON_TERMINAL,
                             .data.non_terminal.expr_type = func_ret_type,
                             .data.non_terminal.resulting_operand =
                                 func_res_opr},
              &parser->return_code) == -1) {
        psa_operand_free(&func_res_opr);
        return psa_error_cleanup(stack, &parser->current_token);
      }
      return 1;
    }
  }
  return 0;
}

int psa_parse_and_emit_function_call(Parser_t *parser, Data_buff_t *data_buff,
                                     sym_table_t *sym_table,
                                     Operand *result_operand,
                                     FILE *input_stream, sym_type_t *ret_type) {

  char *func_identificator = parser->current_token.data.string.data;

  if (func_identificator == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return -1;
  }

  unsigned int key = sym_lookup(sym_table, func_identificator);
  if (!is_key_valid(sym_table, key)) {    
    return psa_speculative_function(parser, data_buff,sym_table,result_operand, input_stream,ret_type); // Nedeklarovaná funkce
  }

  int expected_args = sym_get_arg_count(sym_table, key);
  if (expected_args < 0) {
    set_parser_return_code(parser, SYNTAX_ERR);
    return -1; // variable not a function identifier
  }

  sym_type_t function_return_type = sym_get_type_t(sym_table, key);
  if (function_return_type == FAILED || function_return_type == KEYWORD ||
      function_return_type == UNSET) {
    set_parser_return_code(parser, TYPE_ERR);
    return -1;
  }

  // keep advance token from freeing memory that is still needed.
  // func_identifier stays in func_identificator
  parser->current_token.data.string.data = NULL;
  parser->current_token.type = INVALID_TOKEN;

  // read token after id
  // 1. (
  // 2. () -> Unit
  if (!advance_token(parser, data_buff, input_stream)) {
    free(func_identificator);
    return -1;
  }

  // 2.  asd() -> tokens {asd, unit}
  if (parser->current_token.type == UNIT_TOKEN) {
    if (expected_args != 0) {
      free(func_identificator);
      set_parser_return_code(parser, FUN_ARG_ERR);
      return -1;
    }
    if (!advance_token(parser, data_buff, input_stream)) {
      free(func_identificator);
      return -1;
    }

    Operand dst =
        (result_operand != NULL) ? opr_temp(ir_temp_new()) : opr_none();
    ir_emit(parser->current_func, I_CALL, dst, opr_func(func_identificator),
            opr_none());
    free(func_identificator);

    *ret_type = function_return_type;
    if (result_operand != NULL)
      *result_operand = dst;

    return 0;
  }

  // 1. asd( ) or asd ( ... )
  if (parser->current_token.type != OPENING_BRACE_TOKEN) {
    free(func_identificator);
    set_parser_return_code(parser, LEX_ERR);
    return -1;
  }
  if (!advance_token(parser, data_buff, input_stream)) {
    free(func_identificator);
    return -1;
  }

  // Proccess all arguments ()
  Operand args[MAG_MAX_SIZE];
  int arg_index = 0;
  if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
    while (true) {
      if (arg_index >= expected_args || arg_index >= MAG_MAX_SIZE) {
        set_parser_return_code(parser, FUN_ARG_ERR);
        free(func_identificator);
        for (int i = 0; i < arg_index; i++) {
          psa_operand_free(&args[i]);
        }
        return -1; // too many arguments
      }

      sym_type_t arg_type = UNSET;
      args[arg_index] = opr_none();
      // recursively solve function args: asd( foo())
      if (psa(parser, data_buff, sym_table, &arg_type, &args[arg_index],
              input_stream) == -1) {
        free(func_identificator);
        for (int i = 0; i < arg_index; i++) {
          psa_operand_free(&args[i]);
        }
        return -1;
      }

      arg_index++;

      sym_type_t expected_type =
          sym_get_nth_arg_type(sym_table, key, arg_index - 1);
      if (expected_type == FAILED) {
        set_parser_return_code(parser, FUN_ARG_ERR);
        free(func_identificator);
        for (int i = 0; i < arg_index; i++) {
          psa_operand_free(&args[i]);
        }
        return -1;
      }
      if (expected_type != ANY && arg_type != ANY &&
          expected_type != arg_type) {
        set_parser_return_code(parser, FUN_ARG_ERR);
        free(func_identificator);
        for (int i = 0; i < arg_index; i++) {
          psa_operand_free(&args[i]);
        }
        return -1; // argument missmatch
      }

      if (parser->current_token.type == COMMA_TOKEN) {
        if (!advance_token(parser, data_buff, input_stream)) {
          free(func_identificator);
          for (int i = 0; i < arg_index; i++) {
            psa_operand_free(&args[i]);
          }
          return -1;
        }
      } else {
        break;
      }
    }
  }

  if (parser->current_token.type != CLOSING_BRACE_TOKEN ||
      arg_index != expected_args) {
    set_parser_return_code(parser, FUN_ARG_ERR);
    free(func_identificator);
    for (int i = 0; i < arg_index; i++) {
      psa_operand_free(&args[i]);
    }
    return -1; // missing ')' or arguments
  }

  // advance after function call
  if (!advance_token(parser, data_buff, input_stream)) {
    free(func_identificator);
    for (int i = 0; i < arg_index; i++) {
      psa_operand_free(&args[i]);
    }
    return -1;
  }

  // push arguments in reverse order
  for (int i = arg_index - 1; i >= 0; i--) {
    ir_emit(parser->current_func, I_PUSH_ARG, opr_none(), args[i], opr_none());
    psa_operand_free(&args[i]);
  }

  // store result to dst
  Operand dst = (result_operand != NULL) ? opr_temp(ir_temp_new()) : opr_none();
  ir_emit(parser->current_func, I_CALL, dst, opr_func(func_identificator),
          opr_none());
  free(func_identificator);

  *ret_type = function_return_type;
  if (result_operand != NULL)
    *result_operand = dst;

  return 0;
}

sym_t *find_or_create_speculative_function(Parser_t *parser, sym_table_t *sym_table, const char *identifier) {
  linked_list_t *list = &parser->sp_functions;
  linked_list_set_head_active(list);
  
  for (int i = 0; i < list->size; i++) {
    sym_t *tmp = linked_list_get_data(list);
    if (tmp && tmp->identifier && strcmp(tmp->identifier, identifier) == 0) {
      return tmp;
    }
    linked_list_next(list);
  }

  // Not found -> create new
  sym_t *tmp = calloc(1, sizeof(sym_t));
  if (tmp == NULL) return NULL;

  size_t len = strlen(identifier) + 1;
  tmp->identifier = malloc(len);
  if (tmp->identifier == NULL) {
    free(tmp);
    return NULL;
  }
  memcpy(tmp->identifier, identifier, len);
  
  tmp->arg_count = 0;
  tmp->arg_type = NULL;
  tmp->type = ANY;

  linked_list_insert(list, tmp);
  return tmp;
}


bool parse_speculative_arguments(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, Operand* operand, FILE *input_stream, sym_t *tmp) {
  if (!advance_token(parser, data_buff, input_stream)) return false;

  if (parser->current_token.type == UNIT_TOKEN) {
    return advance_token(parser, data_buff, input_stream);
  }

  if (parser->current_token.type != OPENING_BRACE_TOKEN) return false;
  if (!advance_token(parser, data_buff, input_stream)) return false;

  if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
    while (true) {
      sym_type_t arg_type = UNSET;
      if (!parse_expression(parser, data_buff, sym_table, &arg_type, operand, input_stream)) {
        return false;
      }

      tmp->arg_count++;
      tmp->arg_type = realloc(tmp->arg_type, sizeof(sym_type_t) * tmp->arg_count);
      tmp->arg_type[tmp->arg_count - 1] = arg_type;

      if (parser->current_token.type == COMMA_TOKEN) {
        if (!advance_token(parser, data_buff, input_stream)) return false;
      } else {
        break;
      }
    }
  }

  if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
    return false;
  }

  return advance_token(parser, data_buff, input_stream);
}

bool validate_speculative_arguments(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, Operand* operand, FILE *input_stream, sym_t *tmp) {
  if (!advance_token(parser, data_buff, input_stream)) return false;

  if (parser->current_token.type == UNIT_TOKEN) {
    if (tmp->arg_count != 0) {
      set_parser_return_code(parser, FUN_ARG_ERR);
      return false;
    }
    return advance_token(parser, data_buff, input_stream);
  }

  if (parser->current_token.type != OPENING_BRACE_TOKEN) return false;
  if (!advance_token(parser, data_buff, input_stream)) return false;

  int arg_index = 0;
  if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
    while (true) {
      if (arg_index >= tmp->arg_count) {
        set_parser_return_code(parser, FUN_ARG_ERR);
        return false;
      }

      sym_type_t arg_type = UNSET;
      if (!parse_expression(parser, data_buff, sym_table, &arg_type, operand, input_stream)) {
        return false;
      }

      sym_type_t expected_type = tmp->arg_type[arg_index];
      if (expected_type != ANY && arg_type != ANY && expected_type != arg_type) {
        set_parser_return_code(parser, FUN_ARG_ERR);
        return false;
      }

      arg_index++;

      if (parser->current_token.type == COMMA_TOKEN) {
        if (!advance_token(parser, data_buff, input_stream)) return false;
      } else {
        break;
      }
    }
  }

  if (parser->current_token.type != CLOSING_BRACE_TOKEN || arg_index != tmp->arg_count) {
    return false;
  }

  return advance_token(parser, data_buff, input_stream);
}

int psa_speculative_function(Parser_t *parser, Data_buff_t *data_buff,
                            sym_table_t *sym_table, Operand* operand, FILE *input_stream,
                            sym_type_t *ret_type)
{
  char *id_data = parser->current_token.data.string.data;
  if (!id_data) return -1;

  sym_t *tmp = find_or_create_speculative_function(parser, sym_table, id_data);
  if (!tmp) return -1;

  bool first_time = (tmp->arg_type == NULL && tmp->arg_count == 0); 

  bool success = false;
  if (first_time) {
    success = parse_speculative_arguments(parser, data_buff, sym_table, operand,input_stream ,tmp);
  } else {
    success = validate_speculative_arguments(parser, data_buff, sym_table,operand, input_stream ,tmp);
  }

  if (!success) return -1;

  *ret_type = tmp->type;
  return 0;
}

int psa_is_bool_literal(sym_table_t *sym_table, unsigned int key) {
  if (!is_key_valid(sym_table, key)) {
    return -1;
  }
  if (key == sym_lookup(sym_table, "true"))
    return 1;
  if (key == sym_lookup(sym_table, "false"))
    return 2;

  return -1;
}

unsigned int find_sym_in_scope_i(Parser_t *parser, sym_table_t *sym_table,
                                 char *identifier, unsigned int *scope_id) {
  unsigned int key;
  for (int i = parser->scope_stack.top; i >= 0; i--) {
    Scope_t *scope = stack_access(&parser->scope_stack, i);
    for (int j = 0; j < scope->count; j++) {
      key = scope->keys[j];
      if (sym_cmp_identifier(sym_table, key, identifier)) {
        if (scope_id != NULL) {
          *scope_id = scope->id;
        }
        return key;
      }
    }
  }
  return UINT_MAX;
}

/**
 * @brief AI usage notice: The contents of precedence_table were filled using AI
 * based on the precedence table made by hand in Excel. Model used: Claude
 * Sonnet 5.5 Prompt used: "Fill the static variable at the bottom of this
 * message with values corresponding to the ones in the same cell in the
 * attached spreadsheet. Ignore the row and column labels. Do not make any
 * changes to the variable's definition, only fill its contents. The following
 * format describes how the values correspond (enum value - spreadsheet value):
 *  PTE_EMPTY - empty cell
 *  PTE_LESSER - <
 *  PTE_GREATER - >
 *  PTE_EQUAL - =
 *  PTE_SUCCESS - Úspěch analýzy
 *
 *  static const Precedence_Table_Element_t
 * precedence_table[OP_COUNT+EXTRA_ROWS_COLS_PT][OP_COUNT+EXTRA_ROWS_COLS_PT] =
 * {
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {},
 *    {}
 *  };"
 */
