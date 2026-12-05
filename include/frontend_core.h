#ifndef FRONTEND_CORE_H
#define FRONTEND_CORE_H

#include <stdbool.h>
#include <libretro.h>

#ifdef __cplusplus
extern "C" {
#endif

// Charge le core (.so) et l'initialise. Un seul core à la fois.
bool frontend_core_load(const char *core_path);
// Charge une ROM (décharge la précédente si besoin). Le core doit être chargé.
bool frontend_core_load_game(const char *rom_path);
bool frontend_core_game_loaded(void);
void frontend_core_run(void);
// Décharge seulement la ROM : le core reste chargé, prêt pour une autre ROM.
void frontend_core_unload_game(void);
// Décharge la ROM, puis le core (retro_deinit + dlclose).
void frontend_core_unload(void);

bool frontend_core_load_sram(const char *path);
void frontend_core_save_sram(const char *path);
bool frontend_core_load_save(void);
void frontend_core_save(void);

struct retro_system_av_info * get_avinfo();

#ifdef __cplusplus
}
#endif

#endif
