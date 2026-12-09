#include "CHIP-8_errors.h"
#include <stdio.h>
#include <stdlib.h>

void CHIP8_ERROR_unknown_instruction(const CHIP8_State *state,
                                     CHIP8_GUI_State *gui,
                                     uint16_t opcode) {
    fprintf(stderr,
            "CHIP-8: Error: Unknown instruction at 0x%03X: 0x%04X.\n",
            state->PC,
            opcode);
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_ERROR_not_implemented(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui,
                                 uint16_t opcode) {
    fprintf(stderr,
            "CHIP-8: Error: Instruction at 0x%03X not implemented: 0x%04X.\n",
            state->PC,
            opcode);
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_ERROR_stack_overflow(const CHIP8_State *state,
                                CHIP8_GUI_State *gui) {
    fprintf(stderr,
            "CHIP-8: Error: Stack depth limit excedeed.\n"
            "               Last instruction executed at 0x%03X.\n",
            state->PC);
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_ERROR_stack_underflow(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui) {
    fprintf(stderr,
            "CHIP-8: Error: No data on the stack.\n"
            "               Last instruction executed at 0x%03X.\n",
            state->PC);
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_ERROR_invalid_address(const CHIP8_State *state,
                                 CHIP8_GUI_State *gui) {
    fprintf(stderr,
            "CHIP-8: Error: Invalid memory address access."
            "               Valid address range: 0x000 - 0xFFF.\n"
            "               Last instruction executed at 0x%03X.\n",
            state->PC);
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}
