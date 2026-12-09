#ifndef CHIP8_ERRORS_H
#define CHIP8_ERRORS_H

#include "CHIP-8.h"
#include "CHIP-8_GUI.h"

void CHIP8_ERROR_unknown_instruction(const CHIP8_State *state,
                                     CHIP8_GUI_State *gui,
                                     uint16_t opcode);
void CHIP8_ERROR_not_implemented(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui,
                                 uint16_t opcode);

void CHIP8_ERROR_stack_overflow(const CHIP8_State *state, CHIP8_GUI_State *gui);
void CHIP8_ERROR_stack_underflow(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui);
void CHIP8_ERROR_invalid_address(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui);

#endif
