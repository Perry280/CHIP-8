#include "CHIP-8_GUI.h"
#include <SDL3/SDL_render.h>
#include <stdlib.h>

CHIP8_GUI_State *CHIP8_GUI_init(void) {
    constexpr int width = PIXEL_SIZE * WINDOW_WIDTH_PIXEL;
    constexpr int height = PIXEL_SIZE * WINDOW_HEIGHT_PIXEL;
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
    CHIP8_GUI_State *gui = nullptr;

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

    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_RGBA32,
                                SDL_TEXTUREACCESS_TARGET,
                                width,
                                height);
    if (texture == nullptr) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: Failed to create texture: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    gui = SDL_malloc(sizeof(CHIP8_GUI_State));
    if (gui == nullptr) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "CHIP-8 GUI: malloc failed");
        goto CLEANUP;
    }
    gui->size = WINDOW_WIDTH_PIXEL * WINDOW_HEIGHT_PIXEL * sizeof(bool);
    gui->pixels = SDL_malloc(gui->size);
    if (gui->pixels == nullptr) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "CHIP-8 GUI: malloc failed");
        goto CLEANUP;
    }

    gui->window = window;
    gui->renderer = renderer;
    gui->texture = texture;

    CHIP8_GUI_clear(gui);
    CHIP8_GUI_present(gui);

    return gui;

CLEANUP:
    if (texture != nullptr)
        SDL_DestroyTexture(texture);
    if (renderer != nullptr)
        SDL_DestroyRenderer(renderer);
    if (window != nullptr)
        SDL_DestroyWindow(window);
    if (gui != nullptr)
        SDL_free(gui);

    SDL_Quit();
    exit(EXIT_FAILURE);
}

void CHIP8_GUI_free(CHIP8_GUI_State *gui) {
    if (gui == nullptr)
        return;

    if (gui->pixels != nullptr)
        SDL_free(gui->pixels);
    if (gui->texture != nullptr)
        SDL_DestroyTexture(gui->texture);
    if (gui->renderer != nullptr)
        SDL_DestroyRenderer(gui->renderer);
    if (gui->window != nullptr)
        SDL_DestroyWindow(gui->window);
    SDL_free(gui);
    SDL_Quit();
}

void CHIP8_GUI_clear(CHIP8_GUI_State *gui) {
    memset(gui->pixels, 0, gui->size);
    if (!SDL_SetRenderTarget(gui->renderer, gui->texture)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: set render target texture failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_SetRenderDrawColor(gui->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render draw colour failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_RenderClear(gui->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render clear failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }
    if (!SDL_SetRenderTarget(gui->renderer, nullptr)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: set render target null failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_RenderTexture(gui->renderer, gui->texture, nullptr, nullptr)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render texture failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    return;

CLEANUP:
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_GUI_update_screen(CHIP8_GUI_State *gui) {
    SDL_FRect rect = {.x = 0,
                      .y = 0,
                      .w = (float)PIXEL_SIZE,
                      .h = (float)PIXEL_SIZE};

    // Clean up backbuffer
    if (!SDL_SetRenderTarget(gui->renderer, gui->texture)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: set render target texture failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_SetRenderDrawColor(gui->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render draw colour failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_RenderClear(gui->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render clear failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    // Draw next frame
    if (!SDL_SetRenderDrawColor(gui->renderer,
                                255,
                                255,
                                255,
                                SDL_ALPHA_OPAQUE)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render draw colour failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }

    for (size_t y = 0, i = 0; y < WINDOW_HEIGHT_PIXEL;
         y++, rect.y += PIXEL_SIZE) {
        for (size_t x = 0; x < WINDOW_WIDTH_PIXEL; x++, i++) {
            if (gui->pixels[i]) {
                rect.x = (float)(x * PIXEL_SIZE);
                if (!SDL_RenderFillRect(gui->renderer, &rect)) {
                    SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                                 "CHIP-8 GUI: render fill rect failed: %s",
                                 SDL_GetError());
                    goto CLEANUP;
                }
            }
        }
    }

    if (!SDL_SetRenderTarget(gui->renderer, nullptr)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: set render target null failed: %s",
                     SDL_GetError());

        goto CLEANUP;
    }
    if (!SDL_RenderTexture(gui->renderer, gui->texture, nullptr, nullptr)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render texture failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    return;

CLEANUP:
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}

void CHIP8_GUI_present(CHIP8_GUI_State *gui) {
    if (!SDL_RenderPresent(gui->renderer)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL,
                     "CHIP-8 GUI: render present failed: %s",
                     SDL_GetError());
        goto CLEANUP;
    }

    return;

CLEANUP:
    CHIP8_GUI_free(gui);
    exit(EXIT_FAILURE);
}
