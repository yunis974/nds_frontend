#ifndef frontend_render_h
#define frontend_render_h

#include <libretro.h>
#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Mode autonome : initialise SDL et crée sa propre fenêtre + renderer.
bool frontend_render_SDLinit(void);

// Mode intégré : utilise le renderer (et sa fenêtre) d'un autre programme,
// par exemple le menu. frontend_render_deinit ne les détruira pas.
bool frontend_render_attach(SDL_Renderer *renderer);

//getter to get window and renderer outside frontend_render.c
SDL_Window* frontend_render_get_window(void);
SDL_Renderer* frontend_render_get_renderer(void);

// Le renderer du menu peut avoir une "logical presentation" (taille virtuelle
// mise à l'échelle). Le jeu dessine en pixels réels : on la coupe au début du
// jeu et on remet celle d'avant à la fin. end_game détruit aussi la texture du jeu.
void frontend_render_begin_game(void);
void frontend_render_end_game(void);

//libretro function
bool frontend_render_set_pixel_format(enum retro_pixel_format fmt);
bool frontend_render_set_geometry(const struct retro_game_geometry *geom);
void frontend_render_video_refresh(const void *data, unsigned int width, unsigned int height, size_t pitch);
void frontend_render_present(bool debug, double fps);

// Détruit la texture du jeu. Détruit aussi fenêtre + renderer et quitte SDL
// seulement en mode autonome. //pas depuis l'interface dcp
void frontend_render_deinit(void);

#ifdef __cplusplus
}
#endif

#endif
