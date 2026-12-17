#ifndef CHIP8_ERRORS_H
#define CHIP8_ERRORS_H

#include "CHIP-8.h"

void CHIP8_ERROR_unknown_instruction(const CHIP8_State *state, uint16_t opcode);
void CHIP8_ERROR_not_implemented(const CHIP8_State *state, uint16_t opcode);

void CHIP8_ERROR_stack_overflow(const CHIP8_State *state, uint16_t opcode);
void CHIP8_ERROR_stack_empty(const CHIP8_State *state, uint16_t opcode);
void CHIP8_ERROR_invalid_address(const CHIP8_State *state, uint16_t opcode);

#endif
