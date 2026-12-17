#if __STDC_ENDIAN_NATIVE__ != __STDC_ENDIAN_BIG__                                                  \
    && __STDC_ENDIAN_NATIVE__ != __STDC_ENDIAN_LITTLE__
#error "CHIP-8: Error: system endianness not supported"
#endif

#ifndef CHIP8_H
#define CHIP8_H

#include "CHIP-8_GUI.h"
#include <stdint.h>

#define N_V_REGISTERS   16u
#define MEMORY_SIZE_BIT 12u
#define MEMORY_SIZE     ((uint16_t)(1 << MEMORY_SIZE_BIT))
#define PROGRAM_OFFSET  0x200u
#define STACK_SIZE      48u
#define STACK_MAX_DEPTH 12u

#define FONT_START       0x050u
#define FONT_CHAR_HEIGHT 5u
#define SPRITE_WIDTH     8u

#define REFRESH_RATE     60u
#define NANOSECONDS      1000000000u // nanoseconds in a second
#define FRAME_TIME       ((uint64_t)(NANOSECONDS / REFRESH_RATE))
#define IPS              660u // Must be between 500 and 1000
#define CYCLES_PER_FRAME ((uint64_t)(IPS / REFRESH_RATE))

#define FIRST_NIBBLE(opcode)  ((uint8_t)(((opcode) & 0xF000) >> 12))
#define SECOND_NIBBLE(opcode) ((uint8_t)(((opcode) & 0x0F00) >> 8))
#define THIRD_NIBBLE(opcode)  ((uint8_t)(((opcode) & 0x00F0) >> 4))
#define FOURTH_NIBBLE(opcode) ((uint8_t)((opcode) & 0x000F))

#define SECOND_BYTE(opcode) ((uint8_t)((opcode) & 0x00FF))
#define ADDRESS(opcode)     ((uint16_t)((opcode) & 0x0FFF))

typedef struct CHIP8_State {
    CHIP8_GUI_State *gui;
    uint16_t PC;
    uint16_t I;
    uint8_t SP;

    uint8_t delay_timer;
    uint8_t sound_timer;

    uint8_t V[N_V_REGISTERS];

    uint8_t memory[MEMORY_SIZE];
    uint8_t stack[STACK_SIZE];
} CHIP8_State;

void CHIP8_start(const char *restrict filename);

#endif
