#define _DEFAULT_SOURCE

#include "CHIP-8.h"
#include "CHIP-8_GUI.h"
#include "CHIP-8_errors.h"
#include "CHIP-8_helper.h"
#include <stdbit.h>
#include <stdlib.h>
#include <time.h>

static CHIP8_State state = {.PC = PROGRAM_OFFSET};

static void CHIP8_init(const char *restrict filename) {
    CHIP8_load_program(filename, &state);
    state.gui = CHIP8_GUI_init();
    CHIP8_load_font(&state);
    srandom((unsigned int)time(nullptr));
}

#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
static uint16_t CHIP8_fetch() {
    return *(uint16_t *)(state.memory + state.PC);
}
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
static uint16_t CHIP8_fetch() {
    return (uint16_t)(state.memory[state.PC] << 8) | state.memory[state.PC + 1];
}
#endif

static void CHIP8_draw_sprite(uint8_t VX_value, uint8_t VY_value, uint8_t height, uint16_t opcode) {
    uint16_t I = state.I;
    const uint8_t x = VX_value & (WINDOW_WIDTH_PIXEL - 1);
    uint8_t y = VY_value & (WINDOW_HEIGHT_PIXEL - 1);
    uint8_t VF = 0x00;

    if (y + height < WINDOW_HEIGHT_PIXEL && I + height >= MEMORY_SIZE)
        CHIP8_ERROR_invalid_address(&state, opcode);

    for (uint8_t i = 0; i < height && y < WINDOW_HEIGHT_PIXEL; i++, y++, I++) {
        const uint8_t sprite_row = state.memory[I];
        uint8_t X = x;

        for (uint8_t j = 0; j < SPRITE_WIDTH && X < WINDOW_WIDTH_PIXEL; j++, X++) {
            const bool old_pixel = state.gui->pixels[PIXEL_INDEX(X, y)];
            const bool new_pixel = (bool)(sprite_row & (1 << (7 - j)));

            if (old_pixel != new_pixel) {
                state.gui->pixels[PIXEL_INDEX(X, y)] = new_pixel;
                if (old_pixel)
                    VF = 0x01;
            }
        }
    }
    state.V[0xF] = VF;

    CHIP8_GUI_update_screen(state.gui);
}

static void CHIP8_execute(uint16_t opcode) {
    const uint8_t VX_reg_id = SECOND_NIBBLE(opcode);
    const uint8_t VY_reg_id = THIRD_NIBBLE(opcode);
    const uint8_t VX_value = state.V[VX_reg_id];
    const uint8_t VY_value = state.V[VY_reg_id];
    const uint8_t number = SECOND_BYTE(opcode);
    const uint16_t address = ADDRESS(opcode);

    switch (FIRST_NIBBLE(opcode)) {
        case 0x0:
            switch (address) {
                case 0x0E0:
                    CHIP8_GUI_clear(state.gui);
                    break;
                case 0x0EE:
                    if (state.SP == 0)
                        CHIP8_ERROR_stack_empty(&state, opcode);
                    state.SP -= 2;
#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
                    state.PC = *(uint16_t *)(state.stack + state.SP);
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
                    state.PC = (uint16_t)(state.stack[state.SP] << 8) | state.stack[state.SP + 1];
#endif
                    break;
                default:
                    CHIP8_ERROR_not_implemented(&state, opcode);
            }
            state.PC += 2;
            break;
        case 0x1:
            if (address == MEMORY_SIZE - 1)
                CHIP8_ERROR_invalid_address(&state, opcode);

            state.PC = address;
            break;
        case 0x2:
            if (state.SP == STACK_MAX_DEPTH << 1)
                CHIP8_ERROR_stack_overflow(&state, opcode);
            if (address == MEMORY_SIZE - 1)
                CHIP8_ERROR_invalid_address(&state, opcode);

#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
            *(uint16_t *)(state.stack + state.SP) = state.PC;
            state.SP += 2;
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
            state.stack[state.SP++] = (uint8_t)((state.PC & 0xFF00) >> 8);
            state.stack[state.SP++] = (uint8_t)(state.PC & 0x00FF);
#endif
            state.PC = address;
            break;
        case 0x3:
            if (VX_value == number)
                state.PC += 4;
            else
                state.PC += 2;
            break;
        case 0x4:
            if (VX_value != number)
                state.PC += 4;
            else
                state.PC += 2;
            break;
        case 0x5:
            if (FOURTH_NIBBLE(opcode) != 0x0)
                CHIP8_ERROR_unknown_instruction(&state, opcode);

            if (VX_value == VY_value)
                state.PC += 4;
            else
                state.PC += 2;
            break;
        case 0x6:
            state.V[VX_reg_id] = number;
            state.PC += 2;
            break;
        case 0x7:
            state.V[VX_reg_id] += number;
            state.PC += 2;
            break;
        case 0x8:
            switch (FOURTH_NIBBLE(opcode)) {
                case 0x0:
                    state.V[VX_reg_id] = VY_value;
                    break;
                case 0x1:
                    state.V[VX_reg_id] |= VY_value;
                    break;
                case 0x2:
                    state.V[VX_reg_id] &= VY_value;
                    break;
                case 0x3:
                    state.V[VX_reg_id] ^= VY_value;
                    break;
                case 0x4:
                    state.V[0xF] = VX_value > 0xFF - VY_value ? 0x01 : 0x00;
                    state.V[VX_reg_id] += VY_value;
                    break;
                case 0x5:
                    state.V[0xF] = VX_value >= VY_value ? 0x01 : 0x00;
                    state.V[VX_reg_id] -= VY_value;
                    break;
                case 0x7:
                    state.V[0xF] = VY_value >= VX_value ? 0x01 : 0x00;
                    state.V[VX_reg_id] = VY_value - VX_value;
                    break;
#if COSMAC_VIP
                case 0x6:
                    state.V[0xF] = VY_value & 0x01;
                    state.V[VX_reg_id] = VY_value >> 1;
                    break;
                case 0xE:
                    state.V[0xF] = (VY_value & 0x80) >> 7;
                    state.V[VX_reg_id] = (uint8_t)(VY_value << 1);
                    break;
#else
                case 0x6:
                    state.V[0xF] = VX_value & 0x01;
                    state.V[VX_reg_id] >>= 1;
                    break;
                case 0xE:
                    state.V[0xF] = (VX_value & 0x80) >> 7;
                    state.V[VX_reg_id] = (uint8_t)(VX_value << 1);
                    break;
#endif
                default:
                    CHIP8_ERROR_unknown_instruction(&state, opcode);
            }

            state.PC += 2;
            break;
        case 0x9:
            if (FOURTH_NIBBLE(opcode) != 0x0)
                CHIP8_ERROR_unknown_instruction(&state, opcode);

            if (VX_value != VY_value)
                state.PC += 4;
            else
                state.PC += 2;
            break;
        case 0xA:
            state.I = address;
            state.PC += 2;
            break;
        case 0xB:
#ifdef COSMAC_VIP
            state.I = state.V[0x0] + address;
#else
            state.I = VX_value + address;
#endif
            break;
        case 0xC:
            state.V[VX_reg_id] = (uint8_t)random() & number;
            state.PC += 2;
            break;
        case 0xD:
            CHIP8_draw_sprite(VX_value, VY_value, FOURTH_NIBBLE(opcode), opcode);
            state.PC += 2;
            break;
        case 0xE:
            switch (number) {
                case 0x9E:
                    const uint8_t key_pressed = 0; // TODO: Get key pressed somehow
                    if (VX_value == key_pressed)
                        state.PC += 4;
                    else
                        state.PC += 2;
                    break;
                case 0xA1:
                    const uint8_t key_pressed1 = 0; // TODO: Get key pressed somehow
                    if (VX_value != key_pressed1)
                        state.PC += 4;
                    else
                        state.PC += 2;
                    break;
                default:
                    CHIP8_ERROR_unknown_instruction(&state, opcode);
            }
            break;
        case 0xF:
            switch (number) {
                case 0x07:
                    state.V[VX_reg_id] = state.delay_timer;
                    break;
                case 0x0A:
                    // TODO: block execution until key is pressed;
                    //       delay and sound are still decreased
                    const uint8_t get_key = 1;
                    state.V[VX_reg_id] = get_key;
                    break;
                case 0x15:
                    state.delay_timer = VX_value;
                    break;
                case 0x18:
                    state.sound_timer = VX_value;
                    break;
                case 0x1E:
#ifdef COSMAC_VIP
                    state.I += VX_value;
#else
                    const uint16_t new_I = state.I + VX_value;
                    state.V[0xF] = new_I >= 0x0FFF ? 0x01 : 0x00;
                    state.I = new_I & 0x0FFF;
#endif
                    break;
                case 0x29:
                    state.I = (uint16_t)((state.V[(VX_reg_id)] & 0x0F) * FONT_CHAR_HEIGHT
                                         + FONT_START);
                    break;
                case 0x33:
                    const uint16_t I = state.I;
                    if (I + 2 >= MEMORY_SIZE)
                        CHIP8_ERROR_invalid_address(&state, opcode);

                    uint8_t aux = VX_value;
                    state.memory[I + 2] = aux % 10; // Ones
                    aux /= 10;
                    state.memory[I + 1] = aux % 10; // Tens
                    aux /= 10;
                    state.memory[I] = aux % 10; // Hundreds
                    break;
                case 0x55:
                    if (state.I + VX_reg_id + 1 >= MEMORY_SIZE)
                        CHIP8_ERROR_invalid_address(&state, opcode);

                    memcpy(state.memory + state.I, state.V, VX_reg_id + 1);
#ifdef COSMAC_VIP
                    state.I += (uint16_t)(VX_reg_id + 1);
#endif
                    break;
                case 0x65:
                    if (state.I + VX_reg_id + 1 >= MEMORY_SIZE)
                        CHIP8_ERROR_invalid_address(&state, opcode);

                    memcpy(state.V, state.memory + state.I, VX_reg_id + 1);
#ifdef COSMAC_VIP
                    state.I += (uint16_t)(VX_reg_id + 1);
#endif
                    break;
                default:
                    CHIP8_ERROR_unknown_instruction(&state, opcode);
            }
            state.PC += 2;
            break;
    }
}

static void CHIP8_loop() {
    bool quit = false;
    uint64_t accumulator = 0;
    uint64_t cur_time = SDL_GetTicksNS();

    while (!quit) {
        const uint64_t new_time = SDL_GetTicksNS();
        uint64_t time_diff = new_time - cur_time;
        if (time_diff > NANOSECONDS >> 2)
            time_diff = NANOSECONDS >> 2;
        cur_time = new_time;

        accumulator += time_diff;

        while (accumulator >= FRAME_TIME) {
            for (uint64_t i = 0; i < CYCLES_PER_FRAME; i++)
                CHIP8_execute(CHIP8_fetch());

            if (state.delay_timer > 0)
                state.delay_timer--;
            if (state.sound_timer > 0)
                state.sound_timer--;

            accumulator -= FRAME_TIME;
        }

        CHIP8_GUI_present(state.gui);
    }
}

void CHIP8_start(const char *restrict filename) {
    CHIP8_init(filename);

    CHIP8_loop();

    CHIP8_GUI_free(state.gui);
}
