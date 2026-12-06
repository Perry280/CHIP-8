#ifndef CHIP_8_GUI_H
#define CHIP_8_GUI_H

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdint.h>

#define PIXEL_SIZE          20
#define WINDOW_WIDTH_PIXEL  64
#define WINDOW_HEIGHT_PIXEL 32

#define PIXEL_INDEX(x, y) ((x) * WINDOW_WIDTH_PIXEL + (y))

typedef struct CHIP8_GUI_State {
    SDL_Window *window;
    SDL_Renderer *renderer;
    size_t size;
    bool *pixels; // false -> black | true -> white
} CHIP8_GUI_State;

CHIP8_GUI_State *CHIP8_GUI_init(void);
void CHIP8_GUI_free(CHIP8_GUI_State *state);
void CHIP8_GUI_Set_Pixel(CHIP8_GUI_State *state,
                         uint64_t x,
                         uint64_t y,
                         bool colour);
void CHIP8_GUI_Clear(CHIP8_GUI_State *state);

#endif
