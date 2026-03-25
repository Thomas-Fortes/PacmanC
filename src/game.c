/*
 * game.c — Boucle principale et état du jeu
 */
#include "main.h"

/* Insère le score dans l'historique trié (ordre décroissant) */
static void record_score(Game *g) {
    int s = g->score;
    if (s <= 0) return;
    for (int i = 0; i < SCORE_HISTORY_SIZE; i++) {
        if (s > g->score_history[i]) {
            /* Décaler les scores vers le bas */
            for (int j = SCORE_HISTORY_SIZE - 1; j > i; j--)
                g->score_history[j] = g->score_history[j-1];
            g->score_history[i] = s;
            break;
        }
    }
}

void game_init(Game *g) {
    memset(g, 0, sizeof(Game));
    g->score       = 0;
    g->high_score  = 0;
    g->level       = 1;
    g->state       = GS_ATTRACT;
    g->state_timer = 0;
    g->ghost_eaten_combo = 1;
    g->energizer_active  = 0;
    g->energizer_timer   = 0;
    g->attract_x   = (float)SCREEN_W + 20.0f;
    g->attract_dir = -1; /* Pac-Man va vers la gauche sur l'écran titre */

    maze_init(g);
    g->dots_eaten = 0;
    pacman_init(&g->pac);
    ghosts_init(g);

    g->fruit.active      = 0;
    g->fruit.cell.x      = 13;
    g->fruit.cell.y      = 17;
    g->fruit.type        = 0;
    g->fruit.score_shown = 0;
    g->fruit.score_timer = 0;
}

/* Démarre réellement une partie (après le menu) */
void game_start(Game *g) {
    int hs = g->high_score;
    int hist[SCORE_HISTORY_SIZE];
    for (int i = 0; i < SCORE_HISTORY_SIZE; i++) hist[i] = g->score_history[i];
    memset(g, 0, sizeof(Game));
    g->score       = 0;
    g->high_score  = hs;
    for (int i = 0; i < SCORE_HISTORY_SIZE; i++) g->score_history[i] = hist[i];
    g->level       = 1;
    g->state       = GS_READY;
    g->state_timer = 0;
    g->ghost_eaten_combo = 1;
    maze_init(g);
    g->dots_eaten = 0;
    pacman_init(&g->pac);
    ghosts_init(g);
    g->fruit.active = 0; g->fruit.cell.x = 13; g->fruit.cell.y = 17;
}

void game_reset_positions(Game *g) {
    Pos start = cell_to_pos(13, 23);
    g->pac.pos      = start;
    g->pac.dir      = DIR_LEFT;
    g->pac.next_dir = DIR_LEFT;
    g->pac.dead     = 0;
    g->pac.dead_frame = 0;
    g->pac.dead_timer = 0;
    g->pac.anim_frame = 0;
    ghosts_init(g);
    g->ghost_eaten_combo = 1;
    g->energizer_active  = 0;
    g->energizer_timer   = 0;
}

void game_new_level(Game *g) {
    g->level++;
    g->dots_eaten = 0;
    g->global_dot_counter = 0;
    maze_init(g);
    game_reset_positions(g);
    g->fruit.active = 0;
    g->state = GS_READY;
    g->state_timer = 0;
}

static void update_fruit(Game *g, Uint32 dt) {
    if (!g->fruit.active) {
        if (g->dots_eaten == 70 || g->dots_eaten == 170) {
            g->fruit.active = 1;
            g->fruit.timer  = 0;
            int types[] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7};
            int idx = g->level - 1;
            if (idx > 12) idx = 12;
            g->fruit.type = types[idx];
        }
        return;
    }
    g->fruit.timer += dt;
    if (g->fruit.timer >= 9000) { g->fruit.active = 0; return; }

    if (g->fruit.score_timer > 0) {
        g->fruit.score_timer += dt;
        if (g->fruit.score_timer >= 2000) {
            g->fruit.score_shown = 0;
            g->fruit.score_timer = 0;
        }
    }
    if (!g->pac.dead) {
        Cell pc = pos_to_cell(g->pac.pos.x, g->pac.pos.y);
        if (pc.x == g->fruit.cell.x && pc.y == g->fruit.cell.y) {
            static const int FRUIT_SCORES[] = {100,300,500,500,700,700,1000,1000,
                                                2000,2000,3000,3000,5000};
            int idx = g->fruit.type; if (idx > 12) idx = 12;
            g->score += FRUIT_SCORES[idx];
            if (g->score > g->high_score) g->high_score = g->score;
            g->fruit.score_shown = FRUIT_SCORES[idx];
            g->fruit.score_timer = 1;
            g->fruit.active = 0;
        }
    }
}

/* Animation de la ligne attract (Pac-Man + fantômes traversent l'écran) */
static void update_attract(Game *g, Uint32 dt) {
    g->attract_timer += dt;
    float speed = (float)PACMAN_SPEED * CELL_SIZE / 1000.0f;
    g->attract_x += g->attract_dir * speed * dt;
    /* Reboucle quand Pac-Man sort de l'écran */
    if (g->attract_x < -40.0f)
        g->attract_x = (float)SCREEN_W + 40.0f;
}

void game_update(Game *g, Uint32 dt) {
    switch (g->state) {
        case GS_ATTRACT:
            update_attract(g, dt);
            break;

        case GS_READY:
            g->state_timer += dt;
            if (g->state_timer >= 2000) {
                g->state = GS_PLAYING;
                g->state_timer = 0;
            }
            break;

        case GS_PLAYING:
            pacman_update(g, dt);
            if (g->state == GS_PLAYING) {
                ghosts_update(g, dt);
                update_fruit(g, dt);
            }
            break;

        case GS_DYING:
            g->state_timer += dt;
            if (g->state_timer >= 1000) {
                g->state = GS_PLAYING;
                g->state_timer = 0;
            }
            break;

        case GS_LEVEL_COMPLETE:
            g->state_timer += dt;
            if (g->state_timer >= 2000)
                game_new_level(g);
            break;

        case GS_GAME_OVER:
            if (g->state_timer == 0)
                record_score(g); /* enregistrement unique au passage en GAME_OVER */
            g->state_timer += dt;
            break;
    }
}
