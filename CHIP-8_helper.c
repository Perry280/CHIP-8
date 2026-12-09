#include "CHIP-8_helper.h"
#include "CHIP-8.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void CHIP8_print_registers(const CHIP8_State *state) {
    printf("\nPC    = 0x%04X  I     = 0x%04X  SP    = %" PRIu8 "\n"
           "delay = 0x%04X  sound = 0x%04X\n"
           "V0 = 0x%02X  V1 = 0x%04X  V2 = 0x%04X  V3 = 0x%04X\n"
           "V4 = 0x%02X  V5 = 0x%04X  V6 = 0x%04X  V7 = 0x%04X\n"
           "V8 = 0x%02X  V9 = 0x%04X  VA = 0x%04X  VB = 0x%04X\n"
           "VC = 0x%02X  VD = 0x%04X  VE = 0x%04X  VF = 0x%04X\n\n",
           state->PC,
           state->I,
           state->SP,
           state->delay_timer,
           state->sound_timer,
           state->V[0x0],
           state->V[0x1],
           state->V[0x2],
           state->V[0x3],
           state->V[0x4],
           state->V[0x5],
           state->V[0x6],
           state->V[0x7],
           state->V[0x8],
           state->V[0x9],
           state->V[0xA],
           state->V[0xB],
           state->V[0xC],
           state->V[0xD],
           state->V[0xE],
           state->V[0xF]);
}

void CHIP8_load_font(CHIP8_State *state) {
    constexpr uint8_t font[] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };
    memcpy(state->memory + FONT_START, font, sizeof(font));
}

size_t CHIP8_load_program(const char *restrict filename, CHIP8_State *state) {
    FILE *const f = fopen(filename, "rb");
    if (f == nullptr) {
        fprintf(stderr, "CHIP-8: Error: Program not found.\n");
        goto CLEANUP;
    }

    long program_size = 0;
    if (fseek(f, 0l, SEEK_END) == -1 || (program_size = ftell(f)) == -1
        || fseek(f, 0l, SEEK_SET) == -1) {
        fprintf(stderr, "CHIP-8: Error: Could not read program file.\n");
        goto CLEANUP;
    }

    if (program_size > (MEMORY_SIZE - PROGRAM_OFFSET)) {
        fprintf(stderr, "CHIP-8: Error: Program file too large.\n");
        goto CLEANUP;
    }

    if (fread(state->memory + PROGRAM_OFFSET,
              sizeof(uint8_t),
              (size_t)program_size,
              f)
        != (size_t)program_size) {
        fprintf(stderr, "CHIP-8: Error: Could not load program.\n");
        goto CLEANUP;
    }

    fclose(f);
    return (size_t)program_size;

CLEANUP:
    if (f != nullptr)
        fclose(f);
    exit(EXIT_FAILURE);
}
