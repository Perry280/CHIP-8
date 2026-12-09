#ifndef CHIP8_HELPER_H
#define CHIP8_HELPER_H

#include "CHIP-8.h"
#include <stddef.h>

void CHIP8_print_registers(const CHIP8_State *state);
void CHIP8_load_font(CHIP8_State *state);
size_t CHIP8_load_program(const char *restrict filename, CHIP8_State *state);

#endif
