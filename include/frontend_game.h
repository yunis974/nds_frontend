#ifndef FRONTEND_GAME_H
#define FRONTEND_GAME_H

// API "haut niveau" de nds_frontend : c'est tout ce dont le menu a besoin.
//
//   frontend_game_start(renderer_du_menu, "cores/melondsds_libretro.so", "/roms/jeu.nds");
//   while (en jeu) {
//       SDL_PollEvent(...)          // c'est l'appelant qui lit les événements
//       frontend_game_frame(false);  // une image : retro_run + affichage
//   }
//   frontend_game_stop();            // sauvegarde la SRAM, retour au menu
//   ...
//   frontend_game_shutdown();        // à la fermeture du programme

#include <SDL3/SDL.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// renderer : celui du menu (sa fenêtre est réutilisée), ou NULL si
// frontend_render_SDLinit() a déjà été appelé (mode autonome).
// Le core reste chargé entre deux jeux ; il n'est rechargé que si core_path change.
// La SRAM est lue dans $PEMU_SAVE_DIR/<rom>.sav, sinon à côté de la ROM.
bool frontend_game_start(SDL_Renderer *renderer, const char *core_path, const char *rom_path);

// Une image du jeu : exécute le core puis affiche (SDL_RenderPresent compris).
void frontend_game_frame(bool show_fps);

// Sauvegarde la SRAM, coupe le son, décharge la ROM. Le core reste en mémoire.
void frontend_game_stop(void);

// frontend_game_stop + décharge le core. À appeler avant de quitter.
void frontend_game_shutdown(void);

bool frontend_game_is_running(void);


#ifdef __cplusplus
}
#endif

#endif
