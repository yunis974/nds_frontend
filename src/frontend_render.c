#include "frontend_render.h"
#include <stdio.h>
#include <SDL3/SDL_render.h>


static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static SDL_PixelFormat pixel_format = SDL_PIXELFORMAT_XRGB1555;
static unsigned int frame_width = 0;
static unsigned int frame_height = 0;
static float aspect_ratio = 0.0f;


// false = fenêtre et renderer prêtés par un autre programme (le menu) : on n'y touche pas à la fin
static bool owns_window = false;

// logical presentation du renderer avant le jeu, remise par frontend_render_end_game
static int saved_logical_w = 0;
static int saved_logical_h = 0;
static SDL_RendererLogicalPresentation saved_logical_mode = SDL_LOGICAL_PRESENTATION_DISABLED;

//init the sdl window and renderer context, it check for errors and log them if any
bool frontend_render_SDLinit(void) {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow("NDS Frontend",1280,720,SDL_WINDOW_FULLSCREEN);
    if(!window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if(!renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }
    
    SDL_SetRenderVSync(renderer, 1);

    owns_window = true;
    return true;
}

bool frontend_render_attach(SDL_Renderer *rd)
{
    if (!rd) {
        SDL_Log("frontend_render_attach: renderer is NULL");
        return false;
    }

    renderer = rd;
    window = SDL_GetRenderWindow(rd);
    owns_window = false;
    return window != NULL;
}

void frontend_render_begin_game(void)
{
    if (!renderer)
        return;

    SDL_GetRenderLogicalPresentation(renderer, &saved_logical_w, &saved_logical_h, &saved_logical_mode);
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_SetRenderVSync(renderer, 1);   // le rythme du jeu (59.8 quelque chose fps *jsplus les gars anyway au moment ou j'ecris ça les fps sont mm pas mit a jour on se fait pranker) suit le vsync
}

void frontend_render_end_game(void)
{
    if (texture) SDL_DestroyTexture(texture);
    texture = NULL;
    frame_width = 0;
    frame_height = 0;

    if (!renderer)
        return;

    SDL_SetRenderLogicalPresentation(renderer, saved_logical_w, saved_logical_h, saved_logical_mode);
}



SDL_Window* frontend_render_get_window(void) {
    if (!window) {
        SDL_Log("Window has not been initialized.");
        return NULL;
    }

    return window;
}

SDL_Renderer* frontend_render_get_renderer(void) {
    if (!renderer) {
        SDL_Log("Renderer has not been initialized.");
        return NULL;
    }

    return renderer;
}


/*cette fonction permet de convertir le format de pixel envoyer par le core
dans le bon format correspondant en sdl*/
bool frontend_render_set_pixel_format(enum retro_pixel_format fmt) 
{
    switch (fmt) 
    {
        case RETRO_PIXEL_FORMAT_XRGB8888:
            pixel_format = SDL_PIXELFORMAT_XRGB8888;
            break;
        
        case RETRO_PIXEL_FORMAT_RGB565:
            pixel_format = SDL_PIXELFORMAT_RGB565;
            break;

        case RETRO_PIXEL_FORMAT_0RGB1555:
            pixel_format = SDL_PIXELFORMAT_XRGB1555;
            break;
        
        default:
            SDL_Log("Unknown pixel format: %d", fmt);
            return false;
    }

    return true;
}


/*Cette fonction recupere la sortie video generer par le core et creer 
uen texture sdl avec les bonne dimensions*/
bool frontend_render_set_geometry(const struct retro_game_geometry *geom)
{
    if (texture)
    {
        SDL_DestroyTexture(texture);
    }

    texture = SDL_CreateTexture(renderer, pixel_format, SDL_TEXTUREACCESS_STREAMING, (int)geom->max_width, (int)geom->max_height);
    if (!texture)
    {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    frame_width = geom->base_width;
    frame_height = geom->base_height;
    aspect_ratio = geom->aspect_ratio;

    return true;

}


/*En gros le core il genere une frame dans le pointeur data, nous en le colle sur un rectangle et on l'envoie a l'ecran, yo srx c si con que ça afficher dequoi a l'ecran T_T*/
void frontend_render_video_refresh(const void *data, unsigned int width, unsigned int height, size_t pitch)
{
    if (!data)
    {
        return;
    }

    if (!texture )
    {
        SDL_Log("Texture is NULL.");
        return;
    }

    SDL_Rect rect = {0, 0, (int)width, (int)height};
    SDL_UpdateTexture(texture, &rect, data, (int)pitch);

    frame_width = width;
    frame_height = height;
}



void frontend_render_present(bool debug, double fps)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    if (texture && frame_width && frame_height)
    {
       int out_w, out_h;
       SDL_GetRenderOutputSize(renderer, &out_w, &out_h);

       float ratio = aspect_ratio;
       if (ratio <= 0.0f) {
           ratio = (float)frame_width / (float)frame_height;
       }

       float dst_w = (float)out_w;
       float dst_h = dst_w / ratio;

       if (dst_h > out_h) {
           dst_h = (float)out_h;
           dst_w = dst_h * ratio;
       }

       SDL_FRect src = {0.0f, 0.0f, (float)frame_width, (float)frame_height};
       SDL_FRect dst = 
       {
        (float)(out_w - (int)dst_w) / 2.0f,
        (float)(out_h - (int)dst_h) / 2.0f,
        dst_w,
        dst_h
    };

       SDL_RenderTexture(renderer, texture, &src, &dst);
    }



    if(debug)
    {
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        char buf [64];
        sprintf(buf, "FPS: %f", fps);
        if (!(SDL_RenderDebugText(frontend_render_get_renderer(), 100, 100, buf)))
        {
            SDL_Log("Failed debug msg: %s", SDL_GetError());
        }
    }


    
    SDL_RenderPresent(renderer);

}


void frontend_render_deinit(void)
{
    if (texture) SDL_DestroyTexture(texture);
    texture = NULL;
    frame_width = 0;
    frame_height = 0;

    if (owns_window) {
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window)   SDL_DestroyWindow(window);
        SDL_Quit();
    }
    renderer = NULL;
    window   = NULL;
    owns_window = false;
}

