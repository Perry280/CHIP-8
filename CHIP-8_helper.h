#ifndef CHIP8_HELPER_H
#define CHIP8_HELPER_H

#include "CHIP-8.h"
#include <stddef.h>

void CHIP8_print_registers(const CHIP8_Registers *regs);
void CHIP8_load_font(uint8_t memory[restrict MEMORY_SIZE]);
size_t CHIP8_load_program(const char *restrict filename,
                          uint8_t memory[restrict MEMORY_SIZE]);

#endif
