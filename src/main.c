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

    if (k == SDLK_ESCAPE || k == SDLK_q) {
        *quit = 1;
        return;
    }

    /* Attract / Game Over → démarrer une partie */
    if ((g->state == GS_ATTRACT || g->state == GS_GAME_OVER)
        && (k == SDLK_RETURN || k == SDLK_SPACE)) {
        game_start(g);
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

    if (g->state == GS_ATTRACT) {
        draw_attract(ren, g);
        SDL_RenderPresent(ren);
        return;
    }

    draw_maze(ren, g);
    draw_fruit(ren, &g->fruit);

    int fright_flash = g->energizer_active &&
                       (g->energizer_timer > FRIGHTENED_DURATION - 2000);
    for (int i = 0; i < 4; i++)
        draw_ghost(ren, &g->ghosts[i], fright_flash);

    if (g->state != GS_DYING || g->pac.dead)
        draw_pacman(ren, &g->pac);

    draw_hud(ren, g);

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

    /*
     * Fenêtre redimensionnable à 1.5× la résolution logique.
     * SDL_RenderSetLogicalSize garantit que la résolution interne reste
     * SCREEN_W × SCREEN_H quelle que soit la taille de la fenêtre,
     * avec un letterboxing automatique.
     */
    int win_w = (SCREEN_W * 3) / 2;   /* 672 */
    int win_h = (SCREEN_H * 3) / 2;   /* 816 */

    SDL_Window *win = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        win_w, win_h,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren)
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    /* Résolution logique fixe — le jeu se scale proprement à toute taille */
    SDL_RenderSetLogicalSize(ren, SCREEN_W, SCREEN_H);

    sprites_init(ren);
    srand((unsigned)time(NULL));

    Game g;
    game_init(&g);

    int quit = 0;
    Uint32 last_time = SDL_GetTicks();

    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            handle_input(&g, &e, &quit);

        Uint32 now = SDL_GetTicks();
        Uint32 dt  = now - last_time;
        last_time  = now;
        if (dt > 50) dt = 50;

        if (!quit)
            game_update(&g, dt);

        render(ren, &g);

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
