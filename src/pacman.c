/*
 * pacman.c — Mouvement et logique de Pac-Man
 */
#include "main.h"

/* Position initiale de Pac-Man (centre de la cellule 14,23) */
#define PAC_START_COL 13
#define PAC_START_ROW 23

void pacman_init(Pacman *p) {
    Pos start = cell_to_pos(PAC_START_COL, PAC_START_ROW);
    p->pos       = start;
    p->dir       = DIR_LEFT;
    p->next_dir  = DIR_LEFT;
    p->speed     = (float)PACMAN_SPEED * CELL_SIZE / 1000.0f; /* px/ms */
    p->anim_frame = 0;
    p->anim_timer = 0;
    p->lives      = 3;
    p->dead       = 0;
    p->dead_frame = 0;
    p->dead_timer = 0;
}

/*
 * Tente de snapper la coordonnée v sur le centre de la cellule courante.
 * Tolérance généreuse (6 px) pour rendre les virages plus réactifs.
 */
static void align_to_grid(float *v, float cell_f) {
    float cell_center = ((int)(*v / cell_f)) * cell_f + cell_f / 2.0f;
    float diff = *v - cell_center;
    if (diff < 0) diff = -diff;
    if (diff < 6.0f) *v = cell_center;
}

void pacman_update(Game *g, Uint32 dt) {
    Pacman *p = &g->pac;

    if (p->dead) {
        /* Animation de mort : 11 frames, 80ms chacune */
        p->dead_timer += dt;
        if (p->dead_timer >= 80) {
            p->dead_timer = 0;
            p->dead_frame++;
            if (p->dead_frame >= 11) {
                p->dead = 0;
                p->dead_frame = 0;
                p->lives--;
                if (p->lives <= 0) {
                    g->state = GS_GAME_OVER;
                    g->state_timer = 0;
                } else {
                    g->state = GS_READY;
                    g->state_timer = 0;
                    game_reset_positions(g);
                }
            }
        }
        return;
    }

    float dist = p->speed * dt;

    /* Essai de changement de direction */
    if (p->next_dir != p->dir) {
        float tx = p->pos.x, ty = p->pos.y;
        align_to_grid(&tx, (float)CELL_SIZE);
        align_to_grid(&ty, (float)CELL_SIZE);
        Pos aligned = {tx, ty};
        if (maze_can_move(g, aligned.x, aligned.y, p->next_dir, 0)) {
            p->pos.x = tx;
            p->pos.y = ty;
            p->dir = p->next_dir;
        }
    }

    /*
     * Quand Pac-Man est bloqué dans sa direction courante, on le snape
     * immédiatement sur le centre de la cellule courante pour que le
     * prochain essai de virage puisse réussir depuis une position propre.
     */
    if (p->dir != DIR_NONE && !maze_can_move(g, p->pos.x, p->pos.y, p->dir, 0)) {
        Cell c  = pos_to_cell(p->pos.x, p->pos.y);
        Pos  cp = cell_to_pos(c.x, c.y);
        p->pos.x = cp.x;
        p->pos.y = cp.y;
    }

    /* Déplacement */
    if (p->dir != DIR_NONE && maze_can_move(g, p->pos.x, p->pos.y, p->dir, 0)) {
        switch (p->dir) {
            case DIR_RIGHT: p->pos.x += dist; break;
            case DIR_LEFT:  p->pos.x -= dist; break;
            case DIR_DOWN:  p->pos.y += dist; break;
            case DIR_UP:    p->pos.y -= dist; break;
            default: break;
        }
        /* Tunnel wrap */
        if (p->pos.x < 0)
            p->pos.x += MAZE_COLS * CELL_SIZE;
        if (p->pos.x >= MAZE_COLS * CELL_SIZE)
            p->pos.x -= MAZE_COLS * CELL_SIZE;

        /*
         * Snap perpendiculaire : quand Pac-Man se déplace horizontalement,
         * on le recentre doucement en Y (et vice-versa) pour qu'il reste
         * dans le couloir et puisse tourner proprement.
         */
        if (p->dir == DIR_LEFT || p->dir == DIR_RIGHT) {
            float cy = ((int)(p->pos.y / CELL_SIZE)) * CELL_SIZE + CELL_SIZE / 2.0f;
            if (p->pos.y < cy) p->pos.y += dist * 0.5f;
            else if (p->pos.y > cy) p->pos.y -= dist * 0.5f;
            float diff = p->pos.y - cy; if (diff < 0) diff = -diff;
            if (diff < 1.0f) p->pos.y = cy;
        } else {
            float cx = ((int)(p->pos.x / CELL_SIZE)) * CELL_SIZE + CELL_SIZE / 2.0f;
            if (p->pos.x < cx) p->pos.x += dist * 0.5f;
            else if (p->pos.x > cx) p->pos.x -= dist * 0.5f;
            float diff = p->pos.x - cx; if (diff < 0) diff = -diff;
            if (diff < 1.0f) p->pos.x = cx;
        }
    }

    /* Manger un point */
    Cell c = pos_to_cell(p->pos.x, p->pos.y);
    int cell_type = g->maze[c.y][c.x];
    if (cell_type == CELL_DOT) {
        maze_eat_dot(g, c.x, c.y);
        /* Compteurs pour la ghost-house */
        for (int i = 0; i < 4; i++) {
            if (g->ghosts[i].mode == GHOST_HOUSE || g->ghosts[i].mode == GHOST_LEAVING) {
                g->ghosts[i].dot_counter++;
            }
        }
    } else if (cell_type == CELL_ENERGIZER) {
        maze_eat_dot(g, c.x, c.y);
        ghost_set_frightened(g);
        g->ghost_eaten_combo = 1;
    }

    /* Vérification victoire */
    if (maze_count_dots(g) == 0) {
        g->state = GS_LEVEL_COMPLETE;
        g->state_timer = 0;
    }

    /* Animation bouche */
    p->anim_timer += dt;
    if (p->anim_timer >= 60) {
        p->anim_timer = 0;
        p->anim_frame = (p->anim_frame + 1) % 4;
    }

    /* Score high */
    if (g->score > g->high_score)
        g->high_score = g->score;
}

void pacman_die(Pacman *p) {
    p->dead       = 1;
    p->dead_frame = 0;
    p->dead_timer = 0;
    p->dir        = DIR_NONE;
    p->next_dir   = DIR_NONE;
}
