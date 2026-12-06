#define _DEFAULT_SOURCE

#include "CHIP-8.h"
#include "CHIP-8_GUI.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint8_t memory[MEMORY_SIZE] = {};
static uint16_t stack_ptr = MEMORY_SIZE;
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

    if (fread(memory + PROGRAM_OFFSET, sizeof(uint8_t), (size_t)program_size, f)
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

static inline uint16_t CHIP8_fetch() {
    return (uint16_t)(memory[regs.PC] << 8) | memory[regs.PC + 1];
}

static void CHIP8_call_subroutine(uint16_t address) {
    // TODO: check stack_ptr out of bounds
    stack_ptr--;
    memory[stack_ptr] = (uint8_t)(regs.PC & 0x00FF);
    stack_ptr--;
    memory[stack_ptr] = (uint8_t)((regs.PC & 0xFF00) >> 8);
    regs.PC = address;
}

static void CHIP8_subroutine_return() {
    // TODO: check stack_ptr out of bounds
    regs.PC = (uint16_t)(memory[stack_ptr] << 8) | memory[stack_ptr + 1];
    stack_ptr += 2;
}

static void CHIP8_skip_if_VX_eq_NN(uint8_t V_reg_id, uint8_t number) {
    if (*CHIP8_get_V_register(V_reg_id) == number)
        regs.PC += 2;
}

static void CHIP8_skip_if_VX_neq_NN(uint8_t V_reg_id, uint8_t number) {
    if (*CHIP8_get_V_register(V_reg_id) != number)
        regs.PC += 2;
}

static void CHIP8_skip_if_VX_eq_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    if (*CHIP8_get_V_register(VX_reg_id) == *CHIP8_get_V_register(VY_reg_id))
        regs.PC += 2;
}

static void CHIP8_skip_if_VX_neq_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    if (*CHIP8_get_V_register(VX_reg_id) != *CHIP8_get_V_register(VY_reg_id))
        regs.PC += 2;
}

static void CHIP8_set_VX_to_NN(uint8_t V_reg_id, uint8_t value) {
    uint8_t *const V_reg = CHIP8_get_V_register(V_reg_id);
    *V_reg = value;
}

static void CHIP8_add_NN_to_VX(uint8_t V_reg_id, uint8_t value) {
    uint8_t *const V_reg = CHIP8_get_V_register(V_reg_id);
    *V_reg += value;
}

static void CHIP8_set_VX_to_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    *CHIP8_get_V_register(VX_reg_id) = *CHIP8_get_V_register(VY_reg_id);
}

static void CHIP8_VX_or_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    *CHIP8_get_V_register(VX_reg_id) |= *CHIP8_get_V_register(VY_reg_id);
}

static void CHIP8_VX_and_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    *CHIP8_get_V_register(VX_reg_id) &= *CHIP8_get_V_register(VY_reg_id);
}

static void CHIP8_VX_xor_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    *CHIP8_get_V_register(VX_reg_id) ^= *CHIP8_get_V_register(VY_reg_id);
}

static void CHIP8_VX_plus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    const uint8_t VY_value = *CHIP8_get_V_register(VY_reg_id);
    regs.VF = *VX > 0xff - VY_value ? 1 : 0;
    *VX += VY_value;
}

static void CHIP8_VX_minus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    const uint8_t VY_value = *CHIP8_get_V_register(VY_reg_id);
    regs.VF = *VX >= VY_value ? 0 : 1;
    *VX += VY_value;
}

static void CHIP8_VY_minus_VX(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    *VX = *CHIP8_get_V_register(VY_reg_id) - *VX;
}

#ifdef COSMAC_VIP
static void CHIP8_VX_bitshift_right(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    const uint8_t VY_value = *CHIP8_get_V_register(VY_reg_id);
    regs.VF = VY_value & 1;
    *VX = VY_value >> 1;
}

static void CHIP8_VX_bitshift_left(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    const uint8_t VY_value = *CHIP8_get_V_register(VY_reg_id);
    regs.VF = VY_value & 1;
    *VX = VY_value << 1;
}
#else
static void CHIP8_VX_bitshift_right(uint8_t VX_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    regs.VF = *VX & 1;
    *VX >>= 1;
}

static void CHIP8_VX_bitshift_left(uint8_t VX_reg_id) {
    uint8_t *const VX = CHIP8_get_V_register(VX_reg_id);
    regs.VF = *VX & 1;
    *VX = (uint8_t)(*VX << 1);
}
#endif

static void CHIP8_operation_on_V_registers(uint16_t opcode) {
    switch (FOURTH_NIBBLE(opcode)) {
        case 0x0:
            CHIP8_set_VX_to_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x1:
            CHIP8_VX_or_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x2:
            CHIP8_VX_and_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x3:
            CHIP8_VX_xor_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x4:
            CHIP8_VX_plus_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x5:
            CHIP8_VX_minus_VY(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0x7:
            CHIP8_VY_minus_VX(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
#if COSMAC_VIP
        case 0x6:
            CHIP8_VX_bitshift_right(SECOND_NIBBLE(opcode),
                                    THIRD_NIBBLE(opcode));
            break;
        case 0xE:
            CHIP8_VX_bitshift_left(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
#else

        case 0x6:
            CHIP8_VX_bitshift_right(SECOND_NIBBLE(opcode));
            break;
        case 0xE:
            CHIP8_VX_bitshift_left(SECOND_NIBBLE(opcode));
            break;
#endif
        default:
            // TODO: handle error and cleanup
            fprintf(stderr, "Unknown instruction: 0x%4X.\n", opcode);
    }
}

static void CHIP8_set_V_to_random(uint8_t V_reg_id, uint8_t number) {
    *CHIP8_get_V_register(V_reg_id) = (uint8_t)random() & number;
}

static void CHIP8_draw_sprite(uint8_t VX_reg_id,
                              uint8_t VY_reg_id,
                              uint8_t height) {
    uint16_t I = regs.I;
    uint8_t x = *CHIP8_get_V_register(VX_reg_id) & (WINDOW_WIDTH_PIXEL - 1);
    uint8_t y = *CHIP8_get_V_register(VY_reg_id) & (WINDOW_HEIGHT_PIXEL - 1);
    uint8_t VF = 0;

    for (uint8_t i = 0; i < height && y < WINDOW_HEIGHT_PIXEL; i++, y++, I++) {
        const uint8_t sprite_row = memory[I];
        for (uint8_t j = 0; j < 8; j++) {
            const uint8_t X = x + j;
            if (X >= WINDOW_WIDTH_PIXEL)
                break;

            const bool old_pixel = state->pixels[PIXEL_INDEX(X, y)];
            const bool new_pixel = (bool)(sprite_row & (1 << (7 - j)));
            if (old_pixel != new_pixel) {
                CHIP8_GUI_Set_Pixel(state, X, y, new_pixel);
                if (old_pixel)
                    VF = 1;
            }
        }
    }

    regs.VF = VF;
}

static void CHIP8_skip_if_key_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (*CHIP8_get_V_register(V_reg_id) == key_pressed)
        regs.PC += 2;
}

static void CHIP8_skip_if_key_not_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (*CHIP8_get_V_register(V_reg_id) != key_pressed)
        regs.PC += 2;
}

static void print_registers() {
    const char *const
        str = "\nI  = 0x%04X  PC = 0x%04X\n"
              "V0 = 0x%02X  V1 = 0x%04X  V2 = 0x%04X  V3 = 0x%04X\n"
              "V4 = 0x%02X  V5 = 0x%04X  V6 = 0x%04X  V7 = 0x%04X\n"
              "V8 = 0x%02X  V9 = 0x%04X  VA = 0x%04X  VB = 0x%04X\n"
              "VC = 0x%02X  VD = 0x%04X  VE = 0x%04X  VF = 0x%04X\n"
              "delay = 0x%04X  sound = 0x%04X\n\n";

    printf(str,
           regs.I,
           regs.PC,
           regs.V0,
           regs.V1,
           regs.V2,
           regs.V3,
           regs.V4,
           regs.V5,
           regs.V6,
           regs.V7,
           regs.V8,
           regs.V9,
           regs.VA,
           regs.VB,
           regs.VC,
           regs.VD,
           regs.VE,
           regs.VF,
           regs.delay_timer,
           regs.sound_timer);
}

static void CHIP8_loop(size_t program_size) {
    const size_t program_end = program_size + PROGRAM_OFFSET;
    bool increment_PC = true;

    print_registers();

    while (true) {
        increment_PC = true;
        const uint16_t opcode = CHIP8_fetch();
        printf("opcode: 0x%04X\nfirst nibble: 0x%X\n",
               opcode,
               FIRST_NIBBLE(opcode));
        switch (FIRST_NIBBLE(opcode)) {
            case 0x0:
                switch (ADDRESS(opcode)) {
                    case 0x0E0:
                        CHIP8_GUI_Clear(state);
                        break;
                    case 0x0EE:
                        CHIP8_subroutine_return();
                        increment_PC = false;
                        break;
                    default:
                        fprintf(stderr, "Not implemented: 0NNN.\n");
                }
                break;
            case 0x1:
                regs.PC = ADDRESS(opcode);
                increment_PC = false;
                break;
            case 0x2:
                CHIP8_call_subroutine(ADDRESS(opcode));
                increment_PC = false;
                break;
            case 0x3:
                CHIP8_skip_if_VX_eq_NN(SECOND_NIBBLE(opcode),
                                       SECOND_BYTE(opcode));
                break;
            case 0x4:
                CHIP8_skip_if_VX_neq_NN(SECOND_NIBBLE(opcode),
                                        SECOND_BYTE(opcode));
                break;
            case 0x5:
                if (FOURTH_NIBBLE(opcode) != 0x0) {
                    // TODO: handle error and cleanup
                    fprintf(stderr, "Unknown instruction: 0x%04X.\n", opcode);
                    break;
                }
                CHIP8_skip_if_VX_eq_VY(SECOND_NIBBLE(opcode),
                                       THIRD_NIBBLE(opcode));
                break;
            case 0x6:
                CHIP8_set_VX_to_NN(SECOND_NIBBLE(opcode), SECOND_BYTE(opcode));
                break;
            case 0x7:
                CHIP8_add_NN_to_VX(SECOND_NIBBLE(opcode), SECOND_BYTE(opcode));
                break;
            case 0x8:
                CHIP8_operation_on_V_registers(opcode);
                break;
            case 0x9:
                if (FOURTH_NIBBLE(opcode) != 0x0) {
                    // TODO: handle error and cleanup
                    fprintf(stderr, "Unknown instruction: 0x%04X.\n", opcode);
                    break;
                }
                CHIP8_skip_if_VX_neq_VY(SECOND_NIBBLE(opcode),
                                        THIRD_NIBBLE(opcode));
                break;
            case 0xA:
                regs.I = ADDRESS(opcode);
                break;
            case 0xB:
                regs.PC = regs.V0 + ADDRESS(opcode);
                increment_PC = false;
                break;
            case 0xC:
                CHIP8_set_V_to_random(SECOND_NIBBLE(opcode),
                                      SECOND_BYTE(opcode));
                break;
            case 0xD:
                CHIP8_draw_sprite(SECOND_NIBBLE(opcode),
                                  THIRD_NIBBLE(opcode),
                                  FOURTH_NIBBLE(opcode));
                break;
            case 0xE:
                switch (SECOND_BYTE(opcode)) {
                    case 0x9E:
                        CHIP8_skip_if_key_pressed(SECOND_NIBBLE(opcode));
                        break;
                    case 0xA1:
                        CHIP8_skip_if_key_not_pressed(SECOND_NIBBLE(opcode));
                        break;
                    default:
                        // TODO: handle error and cleanup
                        fprintf(stderr,
                                "Unknown instruction: 0x%04X.\n",
                                opcode);
                }
                break;
            case 0xF:
                switch (SECOND_BYTE(opcode)) {
                    case 0x07:
                        break;
                    case 0x0A:
                        break;
                    case 0x15:
                        break;
                    case 0x18:
                        break;
                    case 0x1E:
                        break;
                    case 0x29:
                        break;
                    case 0x33:
                        break;
                    case 0x55:
                        break;
                    case 0x65:
                        break;
                    default:
                        // TODO: handle error and cleanup
                        fprintf(stderr,
                                "Unknown instruction: 0x%04X.\n",
                                opcode);
                }
                break;
        }

        if (increment_PC) {
            regs.PC += 2;
            if (regs.PC >= program_end)
                break;
        }
        print_registers();
    }
    print_registers();
    getchar();
}

void CHIP8_start(const char *filename) {
    const size_t program_size = CHIP8_load_program(filename);
    state = CHIP8_GUI_init();
    srandom((unsigned int)time(nullptr));

    CHIP8_loop(program_size);
}
