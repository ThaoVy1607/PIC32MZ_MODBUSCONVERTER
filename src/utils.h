/* 
 * File:   utils.h
 * Author: ngoxu
 *
 * Created on October 22, 2024, 8:24 AM
 */

#ifndef UTILS_H
#define	UTILS_H

#include <stdio.h>
#include <string.h>
#include "definitions.h"
#include <ctype.h>

#define bit_set(var, pos)                   var |= (1 << pos)
#define bit_clear(var, pos)                 var &= (~(1 << pos))
#define bit_check(var, pos)                 ((var) & (1<<(pos)))

#ifdef	__cplusplus
extern "C" {
#endif

    uint8_t utils_HexFromChars(char high, char low);
    void utils_HexStringToArray(const char* hex_string, uint8_t* hex_array, size_t array_size);
    uint8_t utils_Make8(uint16_t var, uint8_t offset);
    uint16_t utils_Make16(uint8_t high, uint8_t low);
    void utils_bubble_sort(uint16_t arr[], uint8_t n);

#ifdef	__cplusplus
}
#endif

#endif	/* UTILS_H */

