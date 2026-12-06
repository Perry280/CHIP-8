#ifndef CHIP_8_H
#define CHIP_8_H

#include <stdint.h>

#define MEMORY_SIZE_BIT (12u)
#define MEMORY_SIZE     ((uint16_t)(1 << MEMORY_SIZE_BIT))
#define PROGRAM_OFFSET  (0x200u)

#define FIRST_NIBBLE(opcode)  ((uint8_t)(((opcode) & 0xF000) >> 12))
#define SECOND_NIBBLE(opcode) ((uint8_t)(((opcode) & 0x0F00) >> 8))
#define THIRD_NIBBLE(opcode)  ((uint8_t)(((opcode) & 0x00F0) >> 4))
#define FOURTH_NIBBLE(opcode) ((uint8_t)((opcode) & 0x000F))

#define SECOND_BYTE(opcode) ((uint8_t)((opcode) & 0x00FF))
#define ADDRESS(opcode)     ((uint16_t)((opcode) & 0x0FFF))

typedef struct CHIP8_Registers {
    uint16_t I;
    uint16_t PC;

    uint8_t V0;
    uint8_t V1;
    uint8_t V2;
    uint8_t V3;
    uint8_t V4;
    uint8_t V5;
    uint8_t V6;
    uint8_t V7;
    uint8_t V8;
    uint8_t V9;
    uint8_t VA;
    uint8_t VB;
    uint8_t VC;
    uint8_t VD;
    uint8_t VE;
    uint8_t VF;

    uint8_t delay_timer;
    uint8_t sound_timer;
} CHIP8_Registers;

void CHIP8_start(const char *filename);

#endif
