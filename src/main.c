// Mode autonome : lance directement un jeu, sans le menu.
// Utile pour tester le frontend seul : nds-frontend <core.so> <rom>
#include <SDL3/SDL.h>
#include "frontend_game.h"
#include "frontend_render.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        SDL_Log("Usage: %s <core.so> <rom>", argv[0]);
        return 1;
    }

    // 1. Fenêtre + renderer (à nous, en mode autonome)
    if (!frontend_render_SDLinit()) {
        SDL_Log("Failed to initialize SDL.");
        return 1;
    }

    // 2. Core + ROM + SRAM + audio + input
    if (!frontend_game_start(NULL, argv[1], argv[2])) {
        frontend_game_shutdown();
        frontend_render_deinit();
        return 1;
    }

    // 3. Boucle principale
    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT)
                running = false;
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)
                running = false;
        }

        frontend_game_frame(true);
    }

    // 4. Sauvegarde + nettoyage
    frontend_game_shutdown();
    frontend_render_deinit();
    return 0;
}
