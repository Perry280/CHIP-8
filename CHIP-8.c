#include "CHIP-8.h"
#include "CHIP-8_GUI.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t memory[MEMORY_SIZE] = {};
static CHIP8_Registers regs = {.PC = PROGRAM_OFFSET};
static CHIP8_GUI_State *state = nullptr;

static size_t CHIP8_load_program(const char *filename) {
    FILE *f = fopen(filename, "rb");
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

    if (fread(memory, sizeof(uint8_t), (size_t)program_size, f)
        != (size_t)program_size) {
        fprintf(stderr, "CHIP-8: Error: Could not import program.\n");
        goto CLEANUP;
    }

    fclose(f);
    return (size_t)program_size;

CLEANUP:
    if (f != nullptr)
        fclose(f);
    exit(EXIT_FAILURE);
}

static inline uint16_t CHIP8_fetch() {
    return ((uint16_t *)memory)[regs.PC];
}

static uint8_t *CHIP8_get_V_register(uint8_t V_reg_id) {
    switch (V_reg_id) {
        case 0x0:
            return &(regs.V0);
        case 0x1:
            return &(regs.V1);
        case 0x2:
            return &(regs.V2);
        case 0x3:
            return &(regs.V3);
        case 0x4:
            return &(regs.V4);
        case 0x5:
            return &(regs.V5);
        case 0x6:
            return &(regs.V6);
        case 0x7:
            return &(regs.V7);
        case 0x8:
            return &(regs.V8);
        case 0x9:
            return &(regs.V9);
        case 0xA:
            return &(regs.VA);
        case 0xB:
            return &(regs.VB);
        case 0xC:
            return &(regs.VC);
        case 0xD:
            return &(regs.VD);
        case 0xE:
            return &(regs.VE);
        case 0xF:
            return &(regs.VF);
    }

    return nullptr;
}

static void CHIP8_set_register(uint8_t V_reg_id, uint8_t value) {
    uint8_t *const V_reg = CHIP8_get_V_register(V_reg_id);
    *V_reg = value;
}

static void CHIP8_add_const_to_register(uint8_t V_reg_id, uint8_t value) {
    uint8_t *const V_reg = CHIP8_get_V_register(V_reg_id);
    *V_reg += value;
}

static void CHIP8_draw_sprite(uint8_t VX_reg_id,
                              uint8_t VY_reg_id,
                              uint8_t height) {
    uint16_t I = regs.I;
    uint8_t x = *CHIP8_get_V_register(VX_reg_id) & (WINDOW_WIDTH_PIXEL - 1);
    uint8_t y = *CHIP8_get_V_register(VY_reg_id) & (WINDOW_HEIGHT_PIXEL - 1);
    regs.VF = 0;
}

static void CHIP8_loop(size_t program_size) {
    const size_t program_end = program_size + PROGRAM_OFFSET;
    bool increment_PC = true;

    while (true) {
        increment_PC = true;
        const uint16_t opcode = CHIP8_fetch();
        switch (FIRST_NIBBLE(opcode)) {
            case 0x0:
                const uint16_t address = ADDRESS(opcode);
                switch (address) {
                    case 0x0E0:
                        CHIP8_GUI_Clear(state);
                        break;
                    case 0x0EE:
                        fprintf(stderr,
                                "Not implemented: return from subroutine.\n");
                        break;
                    default:
                        fprintf(
                            stderr,
                            "Not implemented: call machine code routine.\n");
                }
                break;
            case 0x1:
                regs.PC = ADDRESS(opcode);
                increment_PC = false;
                break;
            case 0x2:
                fprintf(stderr, "Not implemented: 0x2.\n");
                break;
            case 0x3:
                fprintf(stderr, "Not implemented: 0x3.\n");
                break;
            case 0x4:
                fprintf(stderr, "Not implemented: 0x4.\n");
                break;
            case 0x5:
                fprintf(stderr, "Not implemented: 0x5.\n");
                break;
            case 0x6:
                CHIP8_set_register(SECOND_NIBBLE(opcode), SECOND_BYTE(opcode));
                break;
            case 0x7:
                CHIP8_add_const_to_register(SECOND_NIBBLE(opcode),
                                            SECOND_BYTE(opcode));
                break;
            case 0x8:
                fprintf(stderr, "Not implemented: 0x8.\n");
                break;
            case 0x9:
                fprintf(stderr, "Not implemented: 0x9.\n");
                break;
            case 0xA:
                regs.I = ADDRESS(opcode);
                break;
            case 0xB:
                fprintf(stderr, "Not implemented: 0xB.\n");
                break;
            case 0xC:
                fprintf(stderr, "Not implemented: 0xC.\n");
                break;
            case 0xD:
                CHIP8_draw_sprite(SECOND_NIBBLE(opcode),
                                  THIRD_NIBBLE(opcode),
                                  FOURTH_NIBBLE(opcode));
                break;
            case 0xE:
                fprintf(stderr, "Not implemented: 0xE.\n");
                break;
            case 0xF:
                fprintf(stderr, "Not implemented: 0xF.\n");
                break;
        }

        if (increment_PC) {
            regs.PC += 2;
            if (regs.PC >= program_end)
                break;
        }
    }
    getchar();
}

void CHIP8_start(const char *filename) {
    const size_t program_size = CHIP8_load_program(filename);
    state = CHIP8_GUI_init();

    CHIP8_loop(program_size);
}
