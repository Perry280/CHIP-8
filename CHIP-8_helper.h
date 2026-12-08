#ifndef CHIP8_HELPER_H
#define CHIP8_HELPER_H

#include "CHIP-8.h"
#include <stddef.h>

void CHIP8_print_registers(const CHIP8_Registers *regs);
void CHIP8_load_font(uint8_t memory[MEMORY_SIZE]);
size_t CHIP8_load_program(const char *filename, uint8_t memory[MEMORY_SIZE]);

#endif
