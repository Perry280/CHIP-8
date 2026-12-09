#define _DEFAULT_SOURCE

#include "CHIP-8.h"
#include "CHIP-8_GUI.h"
#include "CHIP-8_helper.h"
#include <stdbit.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint8_t memory[MEMORY_SIZE] = {};
static uint8_t stack[STACK_SIZE] = {};
static CHIP8_Registers regs = {.PC = PROGRAM_OFFSET};
static CHIP8_GUI_State *state = nullptr;

#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
static inline uint16_t CHIP8_fetch() {
    return *(uint16_t *)(memory + regs.PC);
}

static inline void CHIP8_call_subroutine(uint16_t address) {
    // TODO: check regs.SP out of bounds
    *(uint16_t *)(stack + regs.SP) = regs.PC;
    regs.SP += 2;
    regs.PC = address;
}

static inline void CHIP8_subroutine_return() {
    // TODO: check regs.SP out of bounds
    regs.PC = *(uint16_t *)(stack + regs.SP);
    regs.SP -= 2;
}
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
static inline uint16_t CHIP8_fetch() {
    return (uint16_t)(memory[regs.PC] << 8) | memory[regs.PC + 1];
}

static inline void CHIP8_call_subroutine(uint16_t address) {
    // TODO: check regs.SP out of bounds
    stack[regs.SP++] = (uint8_t)((regs.PC & 0xFF00) >> 8);
    stack[regs.SP++] = (uint8_t)(regs.PC & 0x00FF);
    regs.PC = address;
}

static inline void CHIP8_subroutine_return() {
    // TODO: check regs.SP out of bounds
    regs.SP -= 2;
    regs.PC = (uint16_t)(stack[regs.SP] << 8) | stack[regs.SP + 1];
}
#else
#error "CHIP-8: system endianness not supported"
#endif

static inline void CHIP8_skip_if_V_eq_NN(uint8_t V_reg_id, uint8_t number) {
    if (regs.V[V_reg_id] == number)
        regs.PC += 2;
}

static inline void CHIP8_skip_if_V_neq_NN(uint8_t V_reg_id, uint8_t number) {
    if (regs.V[V_reg_id] != number)
        regs.PC += 2;
}

static inline void CHIP8_skip_if_V_eq_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    if (regs.V[VX_reg_id] == regs.V[VY_reg_id])
        regs.PC += 2;
}

static inline void CHIP8_skip_if_VX_neq_VY(uint8_t VX_reg_id,
                                           uint8_t VY_reg_id) {
    if (regs.V[VX_reg_id] != regs.V[VY_reg_id])
        regs.PC += 2;
}

static inline void CHIP8_set_V_to_NN(uint8_t V_reg_id, uint8_t number) {
    regs.V[V_reg_id] = number;
}

static inline void CHIP8_add_NN_to_V(uint8_t V_reg_id, uint8_t number) {
    regs.V[V_reg_id] += number;
}

static inline void CHIP8_set_VX_to_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    regs.V[VX_reg_id] = regs.V[VY_reg_id];
}

static inline void CHIP8_VX_or_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    regs.V[VX_reg_id] |= regs.V[VY_reg_id];
}

static inline void CHIP8_VX_and_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    regs.V[VX_reg_id] &= regs.V[VY_reg_id];
}

static inline void CHIP8_VX_xor_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    regs.V[VX_reg_id] ^= regs.V[VY_reg_id];
}

static inline void CHIP8_VX_plus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = regs.V[VY_reg_id];
    regs.V[0xF] = regs.V[VX_reg_id] > 0xFF - VY_value ? 0x01 : 0x00;
    regs.V[VX_reg_id] += VY_value;
}

static inline void CHIP8_VX_minus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = regs.V[VY_reg_id];
    regs.V[0xF] = regs.V[VX_reg_id] >= VY_value ? 0x01 : 0x00;
    regs.V[VX_reg_id] -= VY_value;
}

static inline void CHIP8_VY_minus_VX(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VX_value = regs.V[VX_reg_id];
    const uint8_t VY_value = regs.V[VY_reg_id];
    regs.V[0x0F] = VY_value >= VX_value ? 0x01 : 0x00;
    regs.V[VX_reg_id] = VY_value - VX_value;
}

#ifdef COSMAC_VIP
static inline void CHIP8_bitshift_right(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = regs.V[VY_reg_id];
    regs.V[0xF] = VY_value & 0x01;
    regs.V[VX_reg_id] = VY_value >> 1;
}

static inline void CHIP8_bitshift_left(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = regs.V[VY_reg_id];
    regs.V[0xF] = (VY_value & 0x80) >> 7;
    regs.V[VX_reg_id] = (uint8_t)(VY_value << 1);
}
#else
static inline void CHIP8_bitshift_right(uint8_t V_reg_id) {
    regs.V[0xF] = regs.V[V_reg_id] & 0x01;
    regs.V[V_reg_id] >>= 1;
}

static inline void CHIP8_bitshift_left(uint8_t V_reg_id) {
    const uint8_t V_value = regs.V[V_reg_id];
    regs.V[0xF] = (V_value & 0x80) >> 7;
    regs.V[V_reg_id] = (uint8_t)(V_value << 1);
}
#endif

static void CHIP8_operation_on_registers(uint16_t opcode) {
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
            CHIP8_bitshift_right(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
        case 0xE:
            CHIP8_bitshift_left(SECOND_NIBBLE(opcode), THIRD_NIBBLE(opcode));
            break;
#else
        case 0x6:
            CHIP8_bitshift_right(SECOND_NIBBLE(opcode));
            break;
        case 0xE:
            CHIP8_bitshift_left(SECOND_NIBBLE(opcode));
            break;
#endif
        default:
            // TODO: handle error and cleanup
            fprintf(stderr, "Unknown instruction: 0x%4X.\n", opcode);
    }
}

static inline void CHIP_set_index(uint16_t address) {
    regs.I = address;
}

#ifdef COSMAC_VIP
static inline void CHIP8_set_index_with_offset(uint16_t address) {
    regs.I = regs.V[0x0] + address;
}
#else
static inline void CHIP8_set_index_with_offset(uint8_t V_reg_id,
                                               uint16_t address) {
    regs.I = regs.V[V_reg_id] + address;
}
#endif

static inline void CHIP8_set_V_to_random(uint8_t V_reg_id, uint8_t number) {
    regs.V[V_reg_id] = (uint8_t)random() & number;
}

static void CHIP8_draw_sprite(uint8_t VX_reg_id,
                              uint8_t VY_reg_id,
                              uint8_t height) {
    uint16_t I = regs.I;
    uint8_t x = regs.V[VX_reg_id] & (WINDOW_WIDTH_PIXEL - 1);
    uint8_t y = regs.V[VY_reg_id] & (WINDOW_HEIGHT_PIXEL - 1);
    uint8_t VF = 0x00;

    for (uint8_t i = 0; i < height && y < WINDOW_HEIGHT_PIXEL; i++, y++, I++) {
        const uint8_t sprite_row = memory[I];
        for (uint8_t j = 0; j < SPRITE_WIDTH; j++) {
            const uint8_t X = x + j;
            if (X >= WINDOW_WIDTH_PIXEL)
                break;

            const bool old_pixel = state->pixels[PIXEL_INDEX(X, y)];
            const bool new_pixel = (bool)(sprite_row & (1 << (7 - j)));
            if (old_pixel != new_pixel) {
                state->pixels[PIXEL_INDEX(X, y)] = new_pixel;
                if (old_pixel)
                    VF = 0x01;
            }
        }
    }
    regs.V[0xF] = VF;

    CHIP8_GUI_update_screen(state);
}

static inline void CHIP8_skip_if_key_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (regs.V[V_reg_id] == key_pressed)
        regs.PC += 2;
}

static inline void CHIP8_skip_if_key_not_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (regs.V[V_reg_id] == key_pressed)
        regs.PC += 2;
}

static inline void CHIP8_set_V_to_delay(uint8_t V_reg_id) {
    regs.V[V_reg_id] = regs.delay_timer;
}

static inline void CHIP8_get_key(uint8_t V_reg_id) {
    // TODO: block execution until key is pressed;
    //       delay and sound are still decreased
    const uint8_t get_key = 1;
    regs.V[V_reg_id] = get_key;
}

static inline void CHIP8_set_delay(uint8_t V_reg_id) {
    regs.delay_timer = regs.V[V_reg_id];
}

static inline void CHIP8_set_sound(uint8_t V_reg_id) {
    regs.sound_timer = regs.V[V_reg_id];
}

static inline void CHIP8_add_to_I(uint8_t V_reg_id) {
#ifdef COSMAC_VIP
    regs.I += regs.V[V_reg_id];
#else
    const uint16_t new_I = regs.I + regs.V[V_reg_id];
    regs.V[0xF] = new_I >= 0x0FFF ? 0x01 : 0x00;
    regs.I = new_I & 0x0FFF;
#endif
}

static inline void CHIP8_set_I_to_font_char(uint8_t V_reg_id) {
    regs.I = (uint16_t)((regs.V[V_reg_id] & 0x0F) * FONT_CHAR_HEIGHT
                        + FONT_START);
}

static inline void CHIP8_set_BCD(uint8_t V_reg_id) {
    uint8_t VX_value = regs.V[V_reg_id];
    memory[regs.I + 2] = VX_value % 10; // Ones
    VX_value /= 10;
    memory[regs.I + 1] = VX_value % 10; // Tens
    VX_value /= 10;
    memory[regs.I] = VX_value % 10; // Hundreds
}

static inline void CHIP8_regs_store(uint8_t V_reg_id) {
    memcpy(memory + regs.I, regs.V, V_reg_id + 1);
#ifdef COSMAC_VIP
    regs.I += (uint16_t)(V_reg_id + 1);
#endif
}

static inline void CHIP8_regs_load(uint8_t V_reg_id) {
    memcpy(regs.V, memory + regs.I, V_reg_id + 1);
#ifdef COSMAC_VIP
    regs.I += (uint16_t)(V_reg_id + 1);
#endif
}

static void CHIP8_loop(size_t program_size) {
    return;
    const uint16_t program_end = (uint16_t)(program_size + PROGRAM_OFFSET);
    bool increment_PC = true;

    while (true) {
        const uint16_t opcode = CHIP8_fetch();
        switch (FIRST_NIBBLE(opcode)) {
            case 0x0:
                switch (ADDRESS(opcode)) {
                    case 0x0E0:
                        CHIP8_GUI_clear(state);
                        break;
                    case 0x0EE:
                        CHIP8_subroutine_return();
                        break;
                    default:
                        fprintf(stderr, "Not implemented: 0x%04X\n", opcode);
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
                CHIP8_skip_if_V_eq_NN(SECOND_NIBBLE(opcode),
                                      SECOND_BYTE(opcode));
                break;
            case 0x4:
                CHIP8_skip_if_V_neq_NN(SECOND_NIBBLE(opcode),
                                       SECOND_BYTE(opcode));
                break;
            case 0x5:
                if (FOURTH_NIBBLE(opcode) != 0x0) {
                    // TODO: handle error and cleanup
                    fprintf(stderr, "Unknown instruction: 0x%04X.\n", opcode);
                    break;
                }
                CHIP8_skip_if_V_eq_VY(SECOND_NIBBLE(opcode),
                                      THIRD_NIBBLE(opcode));
                break;
            case 0x6:
                CHIP8_set_V_to_NN(SECOND_NIBBLE(opcode), SECOND_BYTE(opcode));
                break;
            case 0x7:
                CHIP8_add_NN_to_V(SECOND_NIBBLE(opcode), SECOND_BYTE(opcode));
                break;
            case 0x8:
                CHIP8_operation_on_registers(opcode);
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
                CHIP_set_index(ADDRESS(opcode));
                break;
            case 0xB:
#ifdef COSMAC_VIP
                CHIP8_set_index_with_offset(ADDRESS(opcode));
#else
                CHIP8_set_index_with_offset(SECOND_NIBBLE(opcode),
                                            ADDRESS(opcode));
#endif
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
                        CHIP8_set_V_to_delay(SECOND_NIBBLE(opcode));
                        break;
                    case 0x0A:
                        CHIP8_get_key(SECOND_NIBBLE(opcode));
                        break;
                    case 0x15:
                        CHIP8_set_delay(SECOND_BYTE(opcode));
                        break;
                    case 0x18:
                        CHIP8_set_sound(SECOND_BYTE(opcode));
                        break;
                    case 0x1E:
                        CHIP8_add_to_I(SECOND_NIBBLE(opcode));
                        break;
                    case 0x29:
                        CHIP8_set_I_to_font_char(SECOND_NIBBLE(opcode));
                        break;
                    case 0x33:
                        CHIP8_set_BCD(SECOND_NIBBLE(opcode));
                        break;
                    case 0x55:
                        CHIP8_regs_store(SECOND_NIBBLE(opcode));
                        break;
                    case 0x65:
                        CHIP8_regs_load(SECOND_NIBBLE(opcode));
                        break;
                    default:
                        // TODO: handle error and cleanup
                        fprintf(stderr,
                                "Unknown instruction: 0x%04X.\n",
                                opcode);
                }
                break;
        }

        // TODO: probably, I don't know
        // if (regs.delay_timer > 0)
        //     regs.delay_timer--;
        // if (regs.sound_timer > 0)
        //     regs.sound_timer--;

        if (increment_PC) {
            regs.PC += 2;
            if (regs.PC >= program_end)
                break;
        } else
            increment_PC = true;
    }
    // TODO: use something else to stop the program
    SDL_Delay(5000u);
}

void CHIP8_start(const char *restrict filename) {
    CHIP8_load_font(memory);
    const size_t program_size = CHIP8_load_program(filename, memory);
    state = CHIP8_GUI_init();
    srandom((unsigned int)time(nullptr));

    CHIP8_loop(program_size);
    CHIP8_GUI_free(state);
}
