#ifndef __SCANNER_H__
#define __SCANNER_H__

#include "fsm.h"
#include <stdio.h>


/**
 * @brief Reads token from specified stream
 * skips all white spaces in between tokens
 * loads read characters to fsm
 * in future will return finished token
 * @param in 
 * @return int for now it returns true or false if token is valid
 */
int get_token(FILE* in);

#endif // __SCANNER_H__