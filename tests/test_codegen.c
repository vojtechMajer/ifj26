/**
 * @file test_codegen.c
 * @brief testy generatora kodu (codegen.c)
 *
 * AI (Claude Opus 5.5, Anthropic): cely tento subor vytvorila AI.
 * Prompt: "Vytvor testovacie programy pre codegen.c a nazvi ho test_codegen.c
 *          (na koniec pridaj tento kod co som ti poslal, odkomentarovany)"
 *
 * Kazdy test zapise vystup generatora do docasneho suboru (tmpfile),
 * precita ho spat a porovna s ocakavanym textom.
 *
 * Preklad a spustenie (z hlavneho priecinka projektu):
 *   gcc -g -std=c11 -Wall -Wextra -Werror -Wpedantic -Isrc \
 *       src/ir.c src/codegen.c tests/test_codegen.c -o tests/test_codegen
 *   ./tests/test_codegen            spusti testy
 *   ./tests/test_codegen prog       vypise ukazkovy program v IFJcode26
 *                                   (da sa poslat do interpretu ic26int)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen.h"
#include "ir.h"

#define OUT_MAX 8192

static int tests_run = 0;
static int tests_failed = 0;

/* --------------------------------------------------------------------------
 * Pomocne funkcie
 * ------------------------------------------------------------------------ */

/**
 * @brief precita cely obsah suboru f do buf (od zaciatku)
 */
static void read_back(FILE *f, char *buf)
{
    size_t n;

    rewind(f);
    n = fread(buf, 1, OUT_MAX - 1, f);
    buf[n] = '\0';
}

/**
 * @brief porovna vystup s ocakavanym textom a vypise PASS/FAIL
 */
static void check(const char *name, const char *got, const char *expected)
{
    tests_run++;
    if (strcmp(got, expected) == 0)
    {
        printf("PASS  %s\n", name);
    }
    else
    {
        tests_failed++;
        printf("FAIL  %s\n", name);
        printf("----- ocakavane -----\n%s", expected);
        printf("----- dostal --------\n%s", got);
        printf("---------------------\n");
    }
}

/**
 * @brief otestuje operand_print na jednom operande
 */
static void test_operand(const char *name, Operand o, const char *expected)
{
    char buf[OUT_MAX];
    FILE *f = tmpfile();

    if (f == NULL)
    {
        printf("FAIL  %s (tmpfile)\n", name);
        tests_run++;
        tests_failed++;
        return;
    }
    operand_print(f, o);
    read_back(f, buf);
    fclose(f);
    check(name, buf, expected);
}

/**
 * @brief otestuje gen_instr na jednej instrukcii
 *
 * Instrukcia sa vytvori cez ir_emit do pomocnej funkcie,
 * aby presla rovnakou cestou ako v realnom programe.
 */
static void test_instr(const char *name, Opcode op, Operand dst, Operand a,
                       Operand b, const char *expected)
{
    char buf[OUT_MAX];
    IrFunc *fn = ir_func_new("tmp");
    FILE *f = tmpfile();

    if (fn == NULL || f == NULL || ir_emit(fn, op, dst, a, b) == NULL)
    {
        printf("FAIL  %s (alokacia)\n", name);
        tests_run++;
        tests_failed++;
        ir_func_free(fn);
        if (f != NULL)
        {
            fclose(f);
        }
        return;
    }
    gen_instr(f, fn->head);
    read_back(f, buf);
    fclose(f);
    ir_func_free(fn);
    check(name, buf, expected);
}

/**
 * @brief otestuje gen_func na celej funkcii
 */
static void test_func(const char *name, IrFunc *fn, const char *expected)
{
    char buf[OUT_MAX];
    FILE *f = tmpfile();

    if (f == NULL)
    {
        printf("FAIL  %s (tmpfile)\n", name);
        tests_run++;
        tests_failed++;
        return;
    }
    gen_func(f, fn);
    read_back(f, buf);
    fclose(f);
    check(name, buf, expected);
}

/* --------------------------------------------------------------------------
 * 1. operand_print
 * ------------------------------------------------------------------------ */

static void tests_operands(void)
{
    printf("\n== operand_print ==\n");
    test_operand("int", opr_int(30), "int@30");
    test_operand("int zaporny", opr_int(-5), "int@-5");
    test_operand("int velky (64 bit)", opr_int(9000000000LL), "int@9000000000");
    test_operand("float", opr_float(3.14), "float@0x1.91eb851eb851fp+1");
    test_operand("bool true", opr_bool(true), "bool@true");
    test_operand("bool false", opr_bool(false), "bool@false");
    test_operand("nil", opr_nil(), "nil@nil");
    test_operand("premenna", opr_var("x", 1), "LF@x$1");
    test_operand("premenna iny scope", opr_var("x", 2), "LF@x$2");
    test_operand("temp", opr_temp(7), "LF@$t7");
    test_operand("navestie", opr_label(3), "$L3");
    test_operand("funkcia", opr_func("add"), "add");
    test_operand("vstavana funkcia", opr_func("print"), "$print");
    test_operand("none", opr_none(), "");
}

/* --------------------------------------------------------------------------
 * 2. retazce a escape sekvencie
 * ------------------------------------------------------------------------ */

static void tests_strings(void)
{
    printf("\n== retazce ==\n");
    test_operand("bez escape", opr_str("ahoj"), "string@ahoj");
    test_operand("prazdny", opr_str(""), "string@");
    test_operand("medzera", opr_str("a b"), "string@a\\032b");
    test_operand("novy riadok", opr_str("a\n"), "string@a\\010");
    test_operand("tabulator", opr_str("\t"), "string@\\009");
    test_operand("mriezka #", opr_str("#"), "string@\\035");
    test_operand("spatne lomitko", opr_str("\\"), "string@\\092");
    test_operand("uvodzovka sa neescapuje", opr_str("\"x\""),
                 "string@\"x\"");
    test_operand("priklad zo zadania",
                 opr_str("retezec s lomitkem \\ a\nnovym#radkem"),
                 "string@retezec\\032s\\032lomitkem\\032\\092\\032a\\010"
                 "novym\\035radkem");
}

/* --------------------------------------------------------------------------
 * 3. gen_instr
 * ------------------------------------------------------------------------ */

static void tests_instructions(void)
{
    Operand t1 = opr_temp(1);
    Operand x = opr_var("x", 1);
    Operand y = opr_var("y", 1);
    Operand n = opr_none();

    printf("\n== gen_instr ==\n");
    test_instr("MOVE", I_MOVE, x, opr_int(5), n, "MOVE LF@x$1 int@5\n");
    test_instr("ADD", I_ADD, t1, x, y, "ADD LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("SUB", I_SUB, t1, x, opr_int(1), "SUB LF@$t1 LF@x$1 int@1\n");
    test_instr("MUL", I_MUL, t1, x, opr_int(30), "MUL LF@$t1 LF@x$1 int@30\n");
    test_instr("DIV", I_DIV, t1, x, y, "DIV LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("IDIV", I_IDIV, t1, x, y, "IDIV LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("CONCAT", I_CONCAT, t1, x, y, "CONCAT LF@$t1 LF@x$1 LF@y$1\n");
    
    test_instr("LT", I_LT, t1, x, y, "LT LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("GT", I_GT, t1, x, y, "GT LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("EQ", I_EQ, t1, x, y, "EQ LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("LE = GT + NOT", I_LE, t1, x, y,
               "GT LF@$t1 LF@x$1 LF@y$1\n"
               "NOT LF@$t1 LF@$t1\n");
    test_instr("GE = LT + NOT", I_GE, t1, x, y,
               "LT LF@$t1 LF@x$1 LF@y$1\n"
               "NOT LF@$t1 LF@$t1\n");
    test_instr("NE = EQ + NOT", I_NE, t1, x, y,
               "EQ LF@$t1 LF@x$1 LF@y$1\n"
               "NOT LF@$t1 LF@$t1\n");
    test_instr("NOT", I_NOT, t1, opr_temp(2), n, "NOT LF@$t1 LF@$t2\n");

    test_instr("INT2FLOAT", I_INT2FLOAT, t1, x, n, "INT2FLOAT LF@$t1 LF@x$1\n");

    test_instr("LABEL", I_LABEL, opr_label(4), n, n, "LABEL $L4\n");
    test_instr("JUMP", I_JUMP, opr_label(4), n, n, "JUMP $L4\n");
    test_instr("JUMPIFFALSE", I_JUMPIFFALSE, opr_label(4), t1, n,
               "JUMPIFEQ $L4 LF@$t1 bool@false\n");

    test_instr("PUSH_ARG", I_PUSH_ARG, n, opr_int(10), n, "PUSHS int@10\n");
    test_instr("CALL s vysledkom", I_CALL, t1, opr_func("add"), n,
               "CALL add\n"
               "MOVE LF@$t1 GF@%ret\n");
    test_instr("CALL bez vysledku", I_CALL, n, opr_func("foo"), n,
               "CALL foo\n");
    test_instr("RETURN s hodnotou", I_RETURN, n, t1, n,
               "MOVE GF@%ret LF@$t1\n"
               "POPFRAME\n"
               "RETURN\n");
    test_instr("RETURN bez hodnoty", I_RETURN, n, n, n,
               "POPFRAME\n"
               "RETURN\n");
    test_instr("JUMPIFTRUE", I_JUMPIFTRUE, opr_label(4), t1, n,
               "JUMPIFEQ $L4 LF@$t1 bool@true\n");
    test_instr("AND", I_AND, t1, x, y, "AND LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("OR", I_OR, t1, x, y, "OR LF@$t1 LF@x$1 LF@y$1\n");
    test_instr("EXIT", I_EXIT, n, opr_int(40), n, "EXIT int@40\n");
}

/* --------------------------------------------------------------------------
 * 4. gen_func
 * ------------------------------------------------------------------------ */

static void tests_functions(void)
{
    IrFunc *fn;

    printf("\n== gen_func ==\n");

    /* def add(a, b) = a + b */
    fn = ir_func_new("add");
    ir_func_add_param(fn, "a");
    ir_func_add_param(fn, "b");
    ir_emit(fn, I_ADD, opr_temp(1), opr_var("a", 1), opr_var("b", 1));
    ir_emit(fn, I_RETURN, opr_none(), opr_temp(1), opr_none());
    test_func("parametre + return", fn,
              "LABEL add\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@a$1\n"
              "DEFVAR LF@b$1\n"
              "POPS LF@a$1\n"
              "POPS LF@b$1\n"
              "DEFVAR LF@$t1\n"
              "ADD LF@$t1 LF@a$1 LF@b$1\n"
              "MOVE GF@%ret LF@$t1\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* funkcia bez return -> implicitny navrat s nil */
    fn = ir_func_new("f");
    ir_emit(fn, I_MOVE, opr_var("x", 1), opr_int(1), opr_none());
    test_func("implicitny navrat", fn,
              "LABEL f\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@x$1\n"
              "MOVE LF@x$1 int@1\n"
              "MOVE GF@%ret nil@nil\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* prazdna funkcia */
    fn = ir_func_new("empty");
    test_func("prazdna funkcia", fn,
              "LABEL empty\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "MOVE GF@%ret nil@nil\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* ta ista premenna a temp viackrat -> DEFVAR len raz */
    fn = ir_func_new("g");
    ir_emit(fn, I_MOVE, opr_var("x", 1), opr_int(1), opr_none());
    ir_emit(fn, I_ADD, opr_temp(1), opr_var("x", 1), opr_var("x", 1));
    ir_emit(fn, I_ADD, opr_var("x", 1), opr_temp(1), opr_temp(1));
    test_func("DEFVAR len raz", fn,
              "LABEL g\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@x$1\n"
              "DEFVAR LF@$t1\n"
              "MOVE LF@x$1 int@1\n"
              "ADD LF@$t1 LF@x$1 LF@x$1\n"
              "ADD LF@x$1 LF@$t1 LF@$t1\n"
              "MOVE GF@%ret nil@nil\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* rovnake meno v roznych blokoch -> dve premenne */
    fn = ir_func_new("h");
    ir_emit(fn, I_MOVE, opr_var("x", 1), opr_int(1), opr_none());
    ir_emit(fn, I_MOVE, opr_var("x", 2), opr_int(2), opr_none());
    test_func("rozne scope", fn,
              "LABEL h\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@x$1\n"
              "DEFVAR LF@x$2\n"
              "MOVE LF@x$1 int@1\n"
              "MOVE LF@x$2 int@2\n"
              "MOVE GF@%ret nil@nil\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* parameter pouzity aj v tele -> nesmie mat druhy DEFVAR */
    fn = ir_func_new("inc");
    ir_func_add_param(fn, "n");
    ir_emit(fn, I_ADD, opr_var("n", 1), opr_var("n", 1), opr_int(1));
    ir_emit(fn, I_RETURN, opr_none(), opr_var("n", 1), opr_none());
    test_func("parameter bez druheho DEFVAR", fn,
              "LABEL inc\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@n$1\n"
              "POPS LF@n$1\n"
              "ADD LF@n$1 LF@n$1 int@1\n"
              "MOVE GF@%ret LF@n$1\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);

    /* while (x < 5) { x = x + 1 } */
    fn = ir_func_new("loop");
    ir_emit(fn, I_MOVE, opr_var("x", 1), opr_int(0), opr_none());
    ir_emit(fn, I_LABEL, opr_label(1), opr_none(), opr_none());
    ir_emit(fn, I_LT, opr_temp(1), opr_var("x", 1), opr_int(5));
    ir_emit(fn, I_JUMPIFFALSE, opr_label(2), opr_temp(1), opr_none());
    ir_emit(fn, I_ADD, opr_var("x", 1), opr_var("x", 1), opr_int(1));
    ir_emit(fn, I_JUMP, opr_label(1), opr_none(), opr_none());
    ir_emit(fn, I_LABEL, opr_label(2), opr_none(), opr_none());
    test_func("cyklus while", fn,
              "LABEL loop\n"
              "CREATEFRAME\n"
              "PUSHFRAME\n"
              "DEFVAR LF@x$1\n"
              "DEFVAR LF@$t1\n"
              "MOVE LF@x$1 int@0\n"
              "LABEL $L1\n"
              "LT LF@$t1 LF@x$1 int@5\n"
              "JUMPIFEQ $L2 LF@$t1 bool@false\n"
              "ADD LF@x$1 LF@x$1 int@1\n"
              "JUMP $L1\n"
              "LABEL $L2\n"
              "MOVE GF@%ret nil@nil\n"
              "POPFRAME\n"
              "RETURN\n");
    ir_func_free(fn);
}

/* --------------------------------------------------------------------------
 * 5. gen_program (+ IrProgram)
 * ------------------------------------------------------------------------ */

/**
 * @brief postavi ukazkovy program:
 *   def add(a, b) = a + b
 *   def main() = val x = add(1, 2)
 */
static IrProgram *build_sample_program(void)
{
    IrProgram *p = ir_program_new();
    IrFunc *m = ir_func_new("main");
    IrFunc *add = ir_func_new("add");

    if (p == NULL || m == NULL || add == NULL)
    {
        ir_program_free(p);
        ir_func_free(m);
        ir_func_free(add);
        return NULL;
    }

    ir_emit(m, I_PUSH_ARG, opr_none(), opr_int(2), opr_none());
    ir_emit(m, I_PUSH_ARG, opr_none(), opr_int(1), opr_none());
    ir_emit(m, I_CALL, opr_temp(2), opr_func("add"), opr_none());
    ir_emit(m, I_MOVE, opr_var("x", 1), opr_temp(2), opr_none());

    ir_func_add_param(add, "a");
    ir_func_add_param(add, "b");
    ir_emit(add, I_ADD, opr_temp(1), opr_var("a", 1), opr_var("b", 1));
    ir_emit(add, I_RETURN, opr_none(), opr_temp(1), opr_none());

    ir_program_add_func(p, m);
    ir_program_add_func(p, add);
    return p;
}

static void tests_program(void)
{
    char buf[OUT_MAX];
    IrProgram *p;
    FILE *f;

    printf("\n== gen_program ==\n");

    p = build_sample_program();
    f = tmpfile();
    if (p == NULL || f == NULL)
    {
        printf("FAIL  program (alokacia)\n");
        tests_run++;
        tests_failed++;
        ir_program_free(p);
        if (f != NULL)
        {
            fclose(f);
        }
        return;
    }

    tests_run++;
    if (p->count == 2)
    {
        printf("PASS  IrProgram pocet funkcii\n");
    }
    else
    {
        tests_failed++;
        printf("FAIL  IrProgram pocet funkcii (%d)\n", p->count);
    }

    gen_program(f, p, "main");
    read_back(f, buf);
    fclose(f);
    ir_program_free(p);

    check("cely program", buf,
          ".IFJcode26\n"
          "DEFVAR GF@%ret\n"
          "CALL main\n"
          "EXIT int@0\n"
          "LABEL main\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@$t2\n"
          "DEFVAR LF@x$1\n"
          "PUSHS int@2\n"
          "PUSHS int@1\n"
          "CALL add\n"
          "MOVE LF@$t2 GF@%ret\n"
          "MOVE LF@x$1 LF@$t2\n"
          "MOVE GF@%ret nil@nil\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL add\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a$1\n"
          "DEFVAR LF@b$1\n"
          "POPS LF@a$1\n"
          "POPS LF@b$1\n"
          "DEFVAR LF@$t1\n"
          "ADD LF@$t1 LF@a$1 LF@b$1\n"
          "MOVE GF@%ret LF@$t1\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $print\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@v\n"
          "DEFVAR LF@t\n"
          "POPS LF@v\n"
          "TYPE LF@t LF@v\n"
          "JUMPIFEQ $print$unit LF@t string@nil\n"
          "WRITE LF@v\n"
          "JUMP $print$end\n"
          "LABEL $print$unit\n"
          "WRITE string@()\n"
          "LABEL $print$end\n"
          "MOVE GF@%ret nil@nil\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $readLine\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@s\n"
          "DEFVAR LF@t\n"
          "READ LF@s string\n"
          "TYPE LF@t LF@s\n"
          "JUMPIFNEQ $readLine$end LF@t string@nil\n"
          "MOVE LF@s string@\n"
          "LABEL $readLine$end\n"
          "MOVE GF@%ret LF@s\n"
          "POPFRAME\n"
          "RETURN\n"
          /* AI (Claude Opus 5.5): ocakavany vystup readInt a readDouble */
          "LABEL $readInt\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@i\n"
          "DEFVAR LF@t\n"
          "READ LF@i int\n"
          "TYPE LF@t LF@i\n"
          "JUMPIFNEQ $readInt$end LF@t string@nil\n"
          "MOVE LF@i int@0\n"
          "LABEL $readInt$end\n"
          "MOVE GF@%ret LF@i\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $readDouble\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@f\n"
          "DEFVAR LF@t\n"
          "READ LF@f float\n"
          "TYPE LF@t LF@f\n"
          "JUMPIFNEQ $readDouble$end LF@t string@nil\n"
          "MOVE LF@f float@0x0p+0\n"
          "LABEL $readDouble$end\n"
          "MOVE GF@%ret LF@f\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $readBoolean\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@b\n"
          "DEFVAR LF@t\n"
          "READ LF@b bool\n"
          "TYPE LF@t LF@b\n"
          "JUMPIFNEQ $readBoolean$end LF@t string@nil\n"
          "MOVE LF@b bool@false\n"
          "LABEL $readBoolean$end\n"
          "MOVE GF@%ret LF@b\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $strLength\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@r\n"
          "POPS LF@a\n"
          "STRLEN LF@r LF@a\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $toInt\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@r\n"
          "POPS LF@a\n"
          "FLOAT2INT LF@r LF@a\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $chr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@r\n"
          "POPS LF@a\n"
          "INT2CHAR LF@r LF@a\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $toStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@t\n"
          "DEFVAR LF@r\n"
          "POPS LF@a\n"
          "TYPE LF@t LF@a\n"
          "JUMPIFEQ $toStr$int LF@t string@int\n"
          "JUMPIFEQ $toStr$float LF@t string@float\n"
          "JUMPIFEQ $toStr$nil LF@t string@nil\n"
          "JUMPIFEQ $toStr$bool LF@t string@bool\n"
          "MOVE LF@r LF@a\n"
          "JUMP $toStr$end\n"
          "LABEL $toStr$int\n"
          "INT2STR LF@r LF@a\n"
          "JUMP $toStr$end\n"
          "LABEL $toStr$float\n"
          "FLOAT2STR LF@r LF@a\n"
          "JUMP $toStr$end\n"
          "LABEL $toStr$nil\n"
          "MOVE LF@r string@()\n"
          "JUMP $toStr$end\n"
          "LABEL $toStr$bool\n"
          "MOVE LF@r string@false\n"
          "JUMPIFEQ $toStr$end LF@a bool@false\n"
          "MOVE LF@r string@true\n"
          "LABEL $toStr$end\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $ord\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@s\n"
          "DEFVAR LF@i\n"
          "DEFVAR LF@len\n"
          "DEFVAR LF@c\n"
          "DEFVAR LF@r\n"
          "POPS LF@s\n"
          "POPS LF@i\n"
          "MOVE LF@r int@-1\n"
          "STRLEN LF@len LF@s\n"
          "LT LF@c LF@i int@0\n"
          "JUMPIFEQ $ord$end LF@c bool@true\n"
          "LT LF@c LF@i LF@len\n"
          "JUMPIFEQ $ord$end LF@c bool@false\n"
          "STRI2INT LF@r LF@s LF@i\n"
          "LABEL $ord$end\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $subStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@s\n"
          "DEFVAR LF@start\n"
          "DEFVAR LF@end\n"
          "DEFVAR LF@len\n"
          "DEFVAR LF@c\n"
          "DEFVAR LF@i\n"
          "DEFVAR LF@ch\n"
          "DEFVAR LF@r\n"
          "POPS LF@s\n"
          "POPS LF@start\n"
          "POPS LF@end\n"
          "STRLEN LF@len LF@s\n"
          "LT LF@c LF@start int@0\n"
          "JUMPIFEQ $subStr$err LF@c bool@true\n"
          "LT LF@c LF@end int@0\n"
          "JUMPIFEQ $subStr$err LF@c bool@true\n"
          "GT LF@c LF@start LF@end\n"
          "JUMPIFEQ $subStr$err LF@c bool@true\n"
          "LT LF@c LF@start LF@len\n"
          "JUMPIFEQ $subStr$err LF@c bool@false\n"
          "GT LF@c LF@end LF@len\n"
          "JUMPIFEQ $subStr$err LF@c bool@true\n"
          "MOVE LF@r string@\n"
          "MOVE LF@i LF@start\n"
          "LABEL $subStr$loop\n"
          "LT LF@c LF@i LF@end\n"
          "JUMPIFEQ $subStr$done LF@c bool@false\n"
          "GETCHAR LF@ch LF@s LF@i\n"
          "CONCAT LF@r LF@r LF@ch\n"
          "ADD LF@i LF@i int@1\n"
          "JUMP $subStr$loop\n"
          "LABEL $subStr$err\n"
          "EXIT int@40\n"
          "LABEL $subStr$done\n"
          "MOVE GF@%ret LF@r\n"
          "POPFRAME\n"
          "RETURN\n");
}

/* --------------------------------------------------------------------------
 * 6. ir_emit kopiruje retazce
 * ------------------------------------------------------------------------ */

static void tests_ownership(void)
{
    char buf[OUT_MAX];
    char name[] = "abc";
    IrFunc *fn = ir_func_new("own");
    FILE *f = tmpfile();

    printf("\n== kopirovanie retazcov ==\n");
    if (fn == NULL || f == NULL)
    {
        printf("FAIL  kopia (alokacia)\n");
        tests_run++;
        tests_failed++;
        ir_func_free(fn);
        if (f != NULL)
        {
            fclose(f);
        }
        return;
    }

    ir_emit(fn, I_MOVE, opr_var(name, 1), opr_int(1), opr_none());
    strcpy(name, "XYZ"); /* parser by svoj token prepisal / uvolnil */

    gen_instr(f, fn->head);
    read_back(f, buf);
    fclose(f);
    ir_func_free(fn);
    check("IR si drzi vlastnu kopiu mena", buf, "MOVE LF@abc$1 int@1\n");
}

/* --------------------------------------------------------------------------
 * main
 * ------------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "prog") == 0)
    {
        IrProgram *p = build_sample_program();

        if (p == NULL)
        {
            return 99;
        }
        gen_program(stdout, p, "main");
        ir_program_free(p);
        return 0;
    }

    tests_operands();
    tests_strings();
    tests_instructions();
    tests_functions();
    tests_program();
    tests_ownership();

    printf("\n%d testov, %d zlyhalo\n", tests_run, tests_failed);
    return tests_failed == 0 ? 0 : 1;
}

/* --------------------------------------------------------------------------
 * Kod testovaneho suboru codegen.c (stav v case vytvorenia testu).
 * Je vypnuty cez #if 0, aby sa neprekladal druhykrat
 * (inak by linker hlasil duplicitne funkcie s src/codegen.c).
 * ------------------------------------------------------------------------ */
#if 0
/**
 * @file codegen.c
 * @author Idris Hradecký
 * @brief generator kodu
 * 
 */

#include "codegen.h"
#include <string.h>
#include <stdio.h>

#define MAX_SEEN 256

static void emit1(FILE *out, char *name, Operand d) //emit1-3 - pomocne funkcie pre gen_instr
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
        case OPR_STR:
            fprintf(out, "string@");
            for (const unsigned char *p = (const unsigned char *)o.v.s; *p; p++)
            {
                if (*p <= 32 || *p == 35 || *p == 92)
                {
                    fprintf(out, "\\%03d", *p);
                } else
                {
                    fputc(*p, out);
                }
            }
            break;
        case OPR_VAR:
            fprintf(out, "LF@%s$%d", o.v.s, o.scope_id);
            break;
        case OPR_FUNC:
            fprintf(out, "%s", o.v.s);
            break;
        default:
            break;
    }
}


typedef struct {
    OperandKind kind;
    int id;
    const char *name;
    int scope_id;
} Seen;

static void def_once(FILE *out, Operand o, Seen *seen, int *count)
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
        if(o.kind == OPR_VAR &&                         // operand je premenna z programu
           strcmp(o.v.s, seen[i].name) == 0 &&          // rovnake meno
           o.scope_id == seen[i].scope_id)              // su z rovnakeho bloku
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
        case I_JUMPIFFALSE:
            fprintf(out, "JUMPIFEQ ");
            operand_print(out, ins->dst);
            fprintf(out, " ");
            operand_print(out, ins->a);
            fprintf(out, " bool@false\n");
            break;
        
        case  I_NOT:
            emit2(out, "NOT", ins->dst, ins->a);
            break;

        case  I_LABEL:
            emit1(out, "LABEL", ins->dst);
            break;
        case  I_JUMP:
            emit1(out, "JUMP", ins->dst);
            break;
        
        case I_PUSH_ARG:
            fprintf(out, "PUSHS ");
            operand_print(out, ins->a);
            fprintf(out, "\n");
            break;
        case I_CALL:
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
        case I_RETURN:
            if (ins->a.kind != OPR_NONE)
            {
                fprintf(out, "MOVE GF@%%ret ");
                operand_print(out, ins->a);
                fprintf(out, "\n");
            }
            fprintf(out, "POPFRAME\nRETURN\n");
            break;
        
        default:
            fprintf(stderr, "codegen: unknown opcode %d\n", ins->op);
            break;
    }
}

void gen_func(FILE *out, IrFunc *f)
{
    fprintf(out, "LABEL %s\n", f->name);
    fprintf(out, "CREATEFRAME\nPUSHFRAME\n");                       // vytvorí lokálny rámec LF

    Seen seen[MAX_SEEN];                                            // pole seen zapisuje ktoré premenné už videl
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
}
#endif
