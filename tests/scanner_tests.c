#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "greatest.h"


#include "../src/scanner.h"
#include "../src/fsm.h"

/* --- Greatest.h Test Cases --- */
#define DATA_BUFF_BASE_CAP 8

TEST test_get_token_integers(void) {

    FILE* f = fopen("./test_1", "w+");
    fprintf(f, "10 10__000 0"); 
    rewind(f);
    
    Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

    Token_t res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(10, res.data.integer);
    ASSERT_EQ(INTEGER_TOKEN, res.type);
    
    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(10000, res.data.integer);
    ASSERT_EQ(INTEGER_TOKEN, res.type);

    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(0, res.data.integer);
    ASSERT_EQ(INTEGER_TOKEN, res.type);
    
    
    fclose(f);
    PASS();
}

TEST test_get_token_doubles(void) {

    FILE* f = fopen("./test_1", "w+");
    fprintf(f, "67.42 0.0__0 10e-3__0"); 
    rewind(f);
    Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

    Token_t res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(67.42, res.data.real);
    ASSERT_EQ(DOUBLE_TOKEN, res.type);
    
    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(0.0, res.data.real);
    ASSERT_EQ(DOUBLE_TOKEN, res.type);

    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(10e-30, res.data.real);
    ASSERT_EQ(DOUBLE_TOKEN, res.type);
    
    fclose(f);
    PASS();
}

TEST test_get_token_string(void) {

    FILE* f = fopen("./test_1", "w+");
    fprintf(f, "\"nemam rad ifj\" \"\"\"multi\nline\tstring\"\"\" "); 
    rewind(f);
    Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

    Token_t res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ( strcmp("nemam rad ifj", res.data.string.data), 0);
    ASSERT_EQ(13, res.data.string.len);
    ASSERT_EQ(STRING_TOKEN, res.type);

    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ( strcmp("multi\nline\tstring", res.data.string.data), 0);
    ASSERT_EQ(17, res.data.string.len);
    ASSERT_EQ(STRING_TOKEN, res.type);
    
    fclose(f);
    PASS();
}

TEST test_get_token_comment(void) {
    // FILE* f = fopen("./test_1", "w+");
    // fprintf(f, "/*\n*/ identificator");
    // rewind(f);
    // Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);
    // Token_t res = get_token(f, &data_buff, NL_OPTIONAL);
    // ASSERT_EQ(IDENTIFIER_TOKEN, res.type);




    FILE* f = fopen("./test_1", "w+");
    fprintf(f, "//asd asasd \n /***Comment****/ /***Comment\n****/ asd");
    rewind(f);
    Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

    Token_t res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(COMMENT_SPACE_TOKEN, res.type);

    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(IDENTIFIER_TOKEN, res.type);

    res = get_token(f, &data_buff, NL_OPTIONAL);
    ASSERT_EQ(EOF_TOKEN, res.type);
    
    fclose(f);
    PASS();
}


/* --- Suites and Main Entry --- */

SUITE(fsm_test_suite) {
    RUN_TEST(test_get_token_integers);
    RUN_TEST(test_get_token_doubles);
    RUN_TEST(test_get_token_string);
    RUN_TEST(test_get_token_comment);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();      
    RUN_SUITE(fsm_test_suite);
    GREATEST_MAIN_END();
}

