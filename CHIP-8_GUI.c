#include "CHIP-8_GUI.h"
#include <SDL3/SDL_render.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

CHIP8_GUI_State *CHIP8_GUI_init(void) {
    constexpr int width = PIXEL_SIZE * WINDOW_WIDTH_PIXEL;
    constexpr int height = PIXEL_SIZE * WINDOW_HEIGHT_PIXEL;
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    CHIP8_GUI_State *state = nullptr;

    if (!SDL_SetAppMetadata("CHIP-8", "1.0", "com.chip8")
        || !SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: Initialization failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    if (!SDL_CreateWindowAndRenderer("CHIP-8",
                                     width,
                                     height,
                                     SDL_WINDOW_RESIZABLE
                                         | SDL_WINDOW_MOUSE_FOCUS
                                         | SDL_WINDOW_INPUT_FOCUS,
                                     &window,
                                     &renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: Cannot create window: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    if (!SDL_SetRenderLogicalPresentation(renderer,
                                          width,
                                          height,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: Failed to set logical presentation: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    state = SDL_malloc(sizeof(CHIP8_GUI_State));
    if (state == nullptr) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "CHIP-8 GUI: malloc failed");
        goto CLEANUP;
    }
    state->size = WINDOW_WIDTH_PIXEL * WINDOW_HEIGHT_PIXEL * sizeof(bool);
    state->pixels = SDL_malloc(state->size);
    if (state->pixels == nullptr) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "CHIP-8 GUI: malloc failed");
        goto CLEANUP;
    }

    state->window = window;
    state->renderer = renderer;

    CHIP8_GUI_Clear(state);

    return state;

CLEANUP:
    if (window != nullptr)
        SDL_DestroyWindow(window);
    if (renderer != nullptr)
        SDL_DestroyRenderer(renderer);
    if (state != nullptr)
        SDL_free(state);

    SDL_Quit();
    exit(EXIT_FAILURE);
}

void CHIP8_GUI_free(CHIP8_GUI_State *state) {
    if (state == nullptr)
        return;

    if (state->pixels != nullptr)
        SDL_free(state->pixels);
    if (state->renderer != nullptr)
        SDL_DestroyRenderer(state->renderer);
    if (state->window != nullptr)
        SDL_DestroyWindow(state->window);
    SDL_free(state);
    SDL_Quit();
}

void CHIP8_GUI_Set_Pixel(CHIP8_GUI_State *state,
                         uint64_t x,
                         uint64_t y,
                         bool colour) {
    const bool rgb = colour ? 255 : 0;
    const SDL_FRect rect = {.x = (float)(x * PIXEL_SIZE),
                            .y = (float)(y * PIXEL_SIZE),
                            .w = (float)PIXEL_SIZE,
                            .h = (float)PIXEL_SIZE};
    state->pixels[x * WINDOW_WIDTH_PIXEL + y] = colour;

    if (!SDL_SetRenderDrawColor(state->renderer,
                                rgb,
                                rgb,
                                rgb,
                                SDL_ALPHA_OPAQUE)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render draw colour failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }

    if (!SDL_RenderFillRect(state->renderer, &rect)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render fill rect failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }
    if (!SDL_RenderPresent(state->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render present failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    return;

CLEANUP:
    CHIP8_GUI_free(state);
    exit(EXIT_FAILURE);
}

void CHIP8_GUI_Clear(CHIP8_GUI_State *state) {
    memset(state->pixels, 0, state->size);
    if (!SDL_SetRenderDrawColor(state->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render draw colour failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_RenderClear(state->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render clear failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }
    if (!SDL_RenderPresent(state->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render present failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    return;

CLEANUP:
    CHIP8_GUI_free(state);
    exit(EXIT_FAILURE);
}
