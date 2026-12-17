#ifndef CHIP8_GUI_H
#define CHIP8_GUI_H

#include <SDL3/SDL.h>

#define PIXEL_SIZE          20u
#define WINDOW_WIDTH_PIXEL  64u
#define WINDOW_HEIGHT_PIXEL 32u

#define PIXEL_INDEX(x, y) ((x) + (y) * WINDOW_WIDTH_PIXEL)

typedef struct CHIP8_GUI_State {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    size_t size;
    bool *pixels; // false -> black | true -> white
} CHIP8_GUI_State;

CHIP8_GUI_State *CHIP8_GUI_init(void);
void CHIP8_GUI_free(CHIP8_GUI_State *gui);
void CHIP8_GUI_clear(CHIP8_GUI_State *gui);
void CHIP8_GUI_update_screen(CHIP8_GUI_State *gui);
void CHIP8_GUI_present(CHIP8_GUI_State *gui);

#endif
