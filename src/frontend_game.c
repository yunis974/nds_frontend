#include "frontend_game.h"
#include "frontend_core.h"
#include "frontend_render.h"
#include "frontend_audio.h"
#include "frontend_input.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool running = false;
static char loaded_core[PATH_MAX];   // chemin du core actuellement chargé ("" = aucun)
static char sram_path[PATH_MAX];
static int targetfps;
#define MAX_RUNS_PER_FRAME 2   // images émulées max entre deux affichages (rattrapage)
static uint64_t time0 = 0;
static int frames = 0;
static double fps = 0.0f;
static SDL_Renderer *g_renderer;


//fonction pour que le framerate soit enfin a genre 59 jsplus cmb jvais me tuer j'ai besoin d'aide fuck le cpp mais j'aime bien en mm temps, ya des voix dans ma tete
static void frontend_game_get_target_fps(void)
{
    double frame_per_second = get_avinfo()->timing.fps;
    double samples_rate = get_avinfo()->timing.sample_rate;
    int bytesPerFrame = (int)(samples_rate / frame_per_second) * 2 * sizeof(int16_t);
    targetfps = bytesPerFrame * 3;

}



// "/roms/Mario Kart.nds" -> "$PEMU_SAVE_DIR/Mario Kart.sav" ou "/roms/Mario Kart.sav"
static void make_sram_path(const char *rom_path, char *out, size_t out_size)
{
    //on check a partir de la rom_path si ya un / , dcp si c un path ou juste le fichier .nds
    const char *slash = strrchr(rom_path, '/');
    //si c juste un nom de fichier bah le nom c direct le path, sinon on pointe sur le / + 1 pour avoir le nom du fichier
    const char *name  = slash ? slash + 1 : rom_path;

    // nom de la ROM sans l'extension,
    size_t name_len = strlen(name);
    const char *dot = strrchr(name, '.');
    //ici on degage juste le .nds ou autre plus tard si on a eu la fois de faire d'autre console mdr
    if (dot && dot != name)
    {
         name_len = (size_t)(dot - name);
    }
       

    //ici on get si on a une var d'environement pour save no jeux, utile surtout sur le pi
    const char *save_dir = getenv("PEMU_SAVE_DIR");
    if (save_dir && save_dir[0]) {
        snprintf(out, out_size, "%s/%.*s.sav", save_dir, (int)name_len, name);
    } else {
        size_t dir_len = slash ? (size_t)(slash - rom_path) + 1 : 0;   // garde le '/'
        snprintf(out, out_size, "%.*s%.*s.sav", (int)dir_len, rom_path, (int)name_len, name);
    }
}

static bool ensure_core(const char *core_path)
{
    if (loaded_core[0] && strcmp(loaded_core, core_path) == 0)
        return true;   // déjà chargé : on évite un dlclose/dlopen à chaque jeu

    if (loaded_core[0]) {
        frontend_core_unload();
        loaded_core[0] = '\0';
    }

    if (!frontend_core_load(core_path))
    {
        return false;
    }
        

    snprintf(loaded_core, sizeof(loaded_core), "%s", core_path);
    return true;
}

bool frontend_game_start(SDL_Renderer *renderer, const char *core_path, const char *rom_path)
{
    if (running)
    {
        frontend_game_stop();
    }
        
    if (renderer && !frontend_render_attach(renderer))
    {   
        return false;
    }

    g_renderer = renderer;
        

    if (!frontend_render_get_renderer())
    {
        SDL_Log("frontend_game_start: no renderer (call frontend_render_SDLinit or pass one)");
        return false;
    }

    if (!ensure_core(core_path)) 
    {
        SDL_Log("Failed to load core: %s", core_path);
        return false;
    }

    frontend_render_begin_game();

    if (!frontend_core_load_game(rom_path)) 
    {
        SDL_Log("Failed to load game: %s", rom_path);
        frontend_render_end_game();
        return false;
    }

    make_sram_path(rom_path, sram_path, sizeof(sram_path));
    if (!frontend_core_load_sram(sram_path))
    {
        SDL_Log("No SRAM loaded (%s)", sram_path);
    }
        

    // Pas de son = on joue quand même (utile sur le Pi tant que l'audio n'est pas réglé)
    if (!frontend_SDL_audio_init((int)get_avinfo()->timing.sample_rate))
    {
        SDL_Log("Audio init failed, playing without sound");
    }

    frontend_game_get_target_fps();
        

    frontend_input_init(frontend_render_get_window());

    running = true;
    return true;
}

void frontend_game_frame(bool show_fps)
{
    if (!running)
        return;

    // On émule jusqu'à avoir assez de son d'avance, mais au plus MAX_RUNS_PER_FRAME
    // images : sinon, si l'émulation est un peu lente (ou sans son : Queued = -1),
    // on ne sort jamais de la boucle -> plus d'affichage, plus de manette, freeze.
    int runs = 0;
    while (runs < MAX_RUNS_PER_FRAME
           && SDL_GetAudioStreamQueued(frontend_audio_get_stream()) < targetfps)
    {
        runs++;
        frontend_core_run();
        frames++;
        uint64_t time_now = SDL_GetTicksNS();
        if (time_now - time0 >= SDL_NS_PER_SECOND)
        {
            fps = frames * (double)SDL_NS_PER_SECOND / (double)(time_now - time0);
            frames = 0;
            time0 = time_now;
        }

    }
    frontend_render_present(show_fps, fps);
}

void frontend_game_stop(void)
{
    if (!running)
        return;

    frontend_core_save_sram(sram_path);
    frontend_SDL_audio_deinit();
    frontend_core_unload_game();
    frontend_render_end_game();
    running = false;
}

void frontend_game_shutdown(void)
{
    frontend_game_stop();
    if (loaded_core[0]) {
        frontend_core_unload();
        loaded_core[0] = '\0';
    }
}

bool frontend_game_is_running(void)
{
    return running;
}
