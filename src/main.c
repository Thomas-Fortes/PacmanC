/*
 * main.c — Point d'entrée, boucle de jeu SDL2
 * Pac-Man - CNAM Projet Structures de Données et Algorithmes
 */
#include "main.h"

static void handle_input(Game *g, SDL_Event *e, int *quit) {
    if (e->type == SDL_QUIT) {
        *quit = 1;
        return;
    }
    if (e->type != SDL_KEYDOWN) return;

    SDL_Keycode k = e->key.keysym.sym;

    /* Quitter */
    if (k == SDLK_ESCAPE || k == SDLK_q) {
        *quit = 1;
        return;
    }

    /* Game Over → Restart */
    if (g->state == GS_GAME_OVER && (k == SDLK_RETURN || k == SDLK_SPACE)) {
        game_init(g);
        return;
    }

    /* Attract → Start */
    if (g->state == GS_ATTRACT && (k == SDLK_RETURN || k == SDLK_SPACE)) {
        game_init(g);
        return;
    }

    /* Directions Pac-Man */
    Direction d = DIR_NONE;
    if (k == SDLK_RIGHT || k == SDLK_d) d = DIR_RIGHT;
    if (k == SDLK_LEFT  || k == SDLK_a) d = DIR_LEFT;
    if (k == SDLK_DOWN  || k == SDLK_s) d = DIR_DOWN;
    if (k == SDLK_UP    || k == SDLK_w) d = DIR_UP;

    if (d != DIR_NONE)
        g->pac.next_dir = d;
}

static void render(SDL_Renderer *ren, Game *g) {
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);

    draw_maze(ren, g);

    /* Fruit */
    draw_fruit(ren, &g->fruit);

    /* Fantômes (sous Pac-Man sauf yeux) */
    int fright_flash = g->energizer_active &&
                       (g->energizer_timer > FRIGHTENED_DURATION - 2000);
    for (int i = 0; i < 4; i++) {
        draw_ghost(ren, &g->ghosts[i], fright_flash);
    }

    /* Pac-Man */
    if (g->state != GS_DYING || g->pac.dead)
        draw_pacman(ren, &g->pac);

    /* HUD */
    draw_hud(ren, g);

    /* Overlays */
    if (g->state == GS_READY)
        draw_ready(ren);
    if (g->state == GS_GAME_OVER)
        draw_game_over(ren);

    SDL_RenderPresent(ren);
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W * 2, SCREEN_H * 2,
        SDL_WINDOW_SHOWN
    );
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    /* Scale ×2 pour mieux voir */
    SDL_RenderSetScale(ren, 2.0f, 2.0f);

    sprites_init(ren);

    Game g;
    game_init(&g);

    srand((unsigned)time(NULL));

    int quit = 0;
    Uint32 last_time = SDL_GetTicks();

    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            handle_input(&g, &e, &quit);

        Uint32 now = SDL_GetTicks();
        Uint32 dt  = now - last_time;
        last_time  = now;
        if (dt > 50) dt = 50; /* cap à 50ms pour éviter les sauts             */

        if (!quit)
            game_update(&g, dt);

        render(ren, &g);

        /* Frame cap si VSync non disponible */
        Uint32 elapsed = SDL_GetTicks() - now;
        if (elapsed < FRAME_MS)
            SDL_Delay(FRAME_MS - elapsed);
    }

    sprites_free();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
