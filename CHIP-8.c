#define _DEFAULT_SOURCE

#include "CHIP-8.h"
#include "CHIP-8_GUI.h"
#include "CHIP-8_errors.h"
#include "CHIP-8_helper.h"
#include <stdbit.h>
#include <stdlib.h>
#include <time.h>

static CHIP8_State state = {.PC = PROGRAM_OFFSET};
static CHIP8_GUI_State *gui = nullptr;

#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
static inline uint16_t CHIP8_fetch() {
    return *(uint16_t *)(state.memory + state.PC);
}

static inline void CHIP8_call_subroutine(uint16_t address) {
    if (state.SP == STACK_MAX_DEPTH << 1)
        CHIP8_ERROR_stack_overflow(&state, gui);
    if (address == MEMORY_SIZE - 1)
        CHIP8_ERROR_invalid_address(&state, gui);
    *(uint16_t *)(state.stack + state.SP) = state.PC;
    state.SP += 2;
    state.PC = address;
}

static inline void CHIP8_subroutine_return() {
    if (state.SP == 0)
        CHIP8_ERROR_stack_underflow(&state, gui);
    state.SP -= 2;
    state.PC = *(uint16_t *)(state.stack + state.SP);
}
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
static inline uint16_t CHIP8_fetch() {
    return (uint16_t)(state.memory[state.PC] << 8) | state.memory[state.PC + 1];
}

static inline void CHIP8_call_subroutine(uint16_t address) {
    if (state.SP == STACK_MAX_DEPTH << 1)
        CHIP8_ERROR_stack_overflow(&state, gui);
    if (address == MEMORY_SIZE - 1)
        CHIP8_ERROR_invalid_address(&state, gui);
    state.stack[state.SP++] = (uint8_t)((state.PC & 0xFF00) >> 8);
    state.stack[state.SP++] = (uint8_t)(state.PC & 0x00FF);
    state.PC = address;
}

static inline void CHIP8_subroutine_return() {
    if (state.SP == 0)
        CHIP8_ERROR_stack_underflow(&state, gui);
    state.SP -= 2;
    state.PC = (uint16_t)(state.stack[state.SP] << 8)
               | state.stack[state.SP + 1];
}
#else
#error "CHIP-8: Error: system endianness not supported"
#endif

static inline void CHIP8_set_PC(uint16_t address) {
    if (address == MEMORY_SIZE - 1)
        CHIP8_ERROR_invalid_address(&state, gui);

    state.PC = address;
}

static inline void CHIP8_skip_if_V_eq_NN(uint8_t V_reg_id, uint8_t number) {
    if (state.V[V_reg_id] == number)
        state.PC += 2;
}

static inline void CHIP8_skip_if_V_neq_NN(uint8_t V_reg_id, uint8_t number) {
    if (state.V[V_reg_id] != number)
        state.PC += 2;
}

static inline void CHIP8_skip_if_V_eq_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    if (state.V[VX_reg_id] == state.V[VY_reg_id])
        state.PC += 2;
}

static inline void CHIP8_skip_if_VX_neq_VY(uint8_t VX_reg_id,
                                           uint8_t VY_reg_id) {
    if (state.V[VX_reg_id] != state.V[VY_reg_id])
        state.PC += 2;
}

static inline void CHIP8_set_V_to_NN(uint8_t V_reg_id, uint8_t number) {
    state.V[V_reg_id] = number;
}

static inline void CHIP8_add_NN_to_V(uint8_t V_reg_id, uint8_t number) {
    state.V[V_reg_id] += number;
}

static inline void CHIP8_set_VX_to_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    state.V[VX_reg_id] = state.V[VY_reg_id];
}

static inline void CHIP8_VX_or_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    state.V[VX_reg_id] |= state.V[VY_reg_id];
}

static inline void CHIP8_VX_and_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    state.V[VX_reg_id] &= state.V[VY_reg_id];
}

static inline void CHIP8_VX_xor_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    state.V[VX_reg_id] ^= state.V[VY_reg_id];
}

static inline void CHIP8_VX_plus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = state.V[VY_reg_id];
    state.V[0xF] = state.V[VX_reg_id] > 0xFF - VY_value ? 0x01 : 0x00;
    state.V[VX_reg_id] += VY_value;
}

static inline void CHIP8_VX_minus_VY(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = state.V[VY_reg_id];
    state.V[0xF] = state.V[VX_reg_id] >= VY_value ? 0x01 : 0x00;
    state.V[VX_reg_id] -= VY_value;
}

static inline void CHIP8_VY_minus_VX(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VX_value = state.V[VX_reg_id];
    const uint8_t VY_value = state.V[VY_reg_id];
    state.V[0x0F] = VY_value >= VX_value ? 0x01 : 0x00;
    state.V[VX_reg_id] = VY_value - VX_value;
}

#ifdef COSMAC_VIP
static inline void CHIP8_bitshift_right(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = state.V[VY_reg_id];
    state.V[0xF] = VY_value & 0x01;
    state.V[VX_reg_id] = VY_value >> 1;
}

static inline void CHIP8_bitshift_left(uint8_t VX_reg_id, uint8_t VY_reg_id) {
    const uint8_t VY_value = state.V[VY_reg_id];
    state.V[0xF] = (VY_value & 0x80) >> 7;
    state.V[VX_reg_id] = (uint8_t)(VY_value << 1);
}
#else
static inline void CHIP8_bitshift_right(uint8_t V_reg_id) {
    state.V[0xF] = state.V[V_reg_id] & 0x01;
    state.V[V_reg_id] >>= 1;
}

static inline void CHIP8_bitshift_left(uint8_t V_reg_id) {
    const uint8_t V_value = state.V[V_reg_id];
    state.V[0xF] = (V_value & 0x80) >> 7;
    state.V[V_reg_id] = (uint8_t)(V_value << 1);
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
            CHIP8_ERROR_unknown_instruction(&state, gui, opcode);
    }
}

static inline void CHIP_set_index(uint16_t address) {
    state.I = address;
}

#ifdef COSMAC_VIP
static inline void CHIP8_set_index_with_offset(uint16_t address) {
    state.I = state.V[0x0] + address;
}
#else
static inline void CHIP8_set_index_with_offset(uint8_t V_reg_id,
                                               uint16_t address) {
    state.I = state.V[V_reg_id] + address;
}
#endif

static inline void CHIP8_set_V_to_random(uint8_t V_reg_id, uint8_t number) {
    state.V[V_reg_id] = (uint8_t)random() & number;
}

static void CHIP8_draw_sprite(uint8_t VX_reg_id,
                              uint8_t VY_reg_id,
                              uint8_t height) {
    uint16_t I = state.I;
    const uint8_t x = state.V[VX_reg_id] & (WINDOW_WIDTH_PIXEL - 1);
    uint8_t y = state.V[VY_reg_id] & (WINDOW_HEIGHT_PIXEL - 1);
    uint8_t VF = 0x00;

    if (y + height < WINDOW_HEIGHT_PIXEL && I + height >= MEMORY_SIZE)
        CHIP8_ERROR_invalid_address(&state, gui);

    for (uint8_t i = 0; i < height && y < WINDOW_HEIGHT_PIXEL; i++, y++, I++) {
        const uint8_t sprite_row = state.memory[I];
        uint8_t X = x;
        for (uint8_t j = 0; j < SPRITE_WIDTH && X < WINDOW_WIDTH_PIXEL;
             j++, X++) {
            const bool old_pixel = gui->pixels[PIXEL_INDEX(X, y)];
            const bool new_pixel = (bool)(sprite_row & (1 << (7 - j)));
            if (old_pixel != new_pixel) {
                gui->pixels[PIXEL_INDEX(X, y)] = new_pixel;
                if (old_pixel)
                    VF = 0x01;
            }
        }
    }
    state.V[0xF] = VF;

    CHIP8_GUI_update_screen(gui);
}

static inline void CHIP8_skip_if_key_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (state.V[V_reg_id] == key_pressed)
        state.PC += 2;
}

static inline void CHIP8_skip_if_key_not_pressed(uint8_t V_reg_id) {
    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
    if (state.V[V_reg_id] == key_pressed)
        state.PC += 2;
}

static inline void CHIP8_set_V_to_delay(uint8_t V_reg_id) {
    state.V[V_reg_id] = state.delay_timer;
}

static inline void CHIP8_get_key(uint8_t V_reg_id) {
    // TODO: block execution until key is pressed;
    //       delay and sound are still decreased
    const uint8_t get_key = 1;
    state.V[V_reg_id] = get_key;
}

static inline void CHIP8_set_delay(uint8_t V_reg_id) {
    state.delay_timer = state.V[V_reg_id];
}

static inline void CHIP8_set_sound(uint8_t V_reg_id) {
    state.sound_timer = state.V[V_reg_id];
}

static inline void CHIP8_add_to_I(uint8_t V_reg_id) {
#ifdef COSMAC_VIP
    state.I += state.V[V_reg_id];
#else
    const uint16_t new_I = state.I + state.V[V_reg_id];
    state.V[0xF] = new_I >= 0x0FFF ? 0x01 : 0x00;
    state.I = new_I & 0x0FFF;
#endif
}

static inline void CHIP8_set_I_to_font_char(uint8_t V_reg_id) {
    state.I = (uint16_t)((state.V[V_reg_id] & 0x0F) * FONT_CHAR_HEIGHT
                         + FONT_START);
}

static inline void CHIP8_set_BCD(uint8_t V_reg_id) {
    const uint16_t I = state.I;
    if (I + 2 >= MEMORY_SIZE)
        CHIP8_ERROR_invalid_address(&state, gui);

    uint8_t VX_value = state.V[V_reg_id];
    state.memory[I + 2] = VX_value % 10; // Ones
    VX_value /= 10;
    state.memory[I + 1] = VX_value % 10; // Tens
    VX_value /= 10;
    state.memory[I] = VX_value % 10; // Hundreds
}

static inline void CHIP8_regs_store(uint8_t V_reg_id) {
    memcpy(state.memory + state.I, state.V, V_reg_id + 1);
#ifdef COSMAC_VIP
    state.I += (uint16_t)(V_reg_id + 1);
#endif
}

static inline void CHIP8_regs_load(uint8_t V_reg_id) {
    memcpy(state.V, state.memory + state.I, V_reg_id + 1);
#ifdef COSMAC_VIP
    state.I += (uint16_t)(V_reg_id + 1);
#endif
}

static void CHIP8_loop(size_t program_size) {
    const uint16_t program_end = (uint16_t)(program_size + PROGRAM_OFFSET);
    bool increment_PC = true;

    while (true) {
        const uint16_t opcode = CHIP8_fetch();
        switch (FIRST_NIBBLE(opcode)) {
            case 0x0:
                switch (ADDRESS(opcode)) {
                    case 0x0E0:
                        CHIP8_GUI_clear(gui);
                        break;
                    case 0x0EE:
                        CHIP8_subroutine_return();
                        break;
                    default:
                        CHIP8_ERROR_not_implemented(&state, gui, opcode);
                }
                break;
            case 0x1:
                CHIP8_set_PC(ADDRESS(opcode));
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
                if (FOURTH_NIBBLE(opcode) != 0x0)
                    CHIP8_ERROR_unknown_instruction(&state, gui, opcode);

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
                if (FOURTH_NIBBLE(opcode) != 0x0)
                    CHIP8_ERROR_unknown_instruction(&state, gui, opcode);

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
                        CHIP8_ERROR_unknown_instruction(&state, gui, opcode);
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
                        CHIP8_ERROR_unknown_instruction(&state, gui, opcode);
                }
                break;
        }

        // TODO: probably, I don't know
        // if (state.delay_timer > 0)
        //     state.delay_timer--;
        // if (state.sound_timer > 0)
        //     state.sound_timer--;

        if (increment_PC) {
            state.PC += 2;
            if (state.PC >= program_end)
                break;
        } else
            increment_PC = true;
    }
    // TODO: use something else to stop the program
    SDL_Delay(5000u);
}

void CHIP8_start(const char *restrict filename) {
    CHIP8_load_font(&state);
    const size_t program_size = CHIP8_load_program(filename, &state);
    gui = CHIP8_GUI_init();
    srandom((unsigned int)time(nullptr));

    CHIP8_loop(program_size);
    CHIP8_GUI_free(gui);
}
