/*
 * ghost.c — IA des fantômes (fidèle à l'original Namco 1980)
 *
 * Références comportements :
 *  - Blinky  (rouge)  : cible = position exacte de Pac-Man
 *  - Pinky   (rose)   : cible = 4 cases devant Pac-Man
 *  - Inky    (cyan)   : cible = reflet de Blinky par rapport à 2 cases devant Pac-Man
 *  - Clyde   (orange) : cible = Pac-Man si dist > 8, sinon coin SW
 */
#include "main.h"
#include <math.h>

/* Positions de départ dans la ghost-house */
static const int GHOST_START_COL[4] = { 13, 13, 11, 15 };
static const int GHOST_START_ROW[4] = { 11, 14, 14, 14 };

/* Coins de scatter */
static const Cell SCATTER_TARGET[4] = {
    { 25,  0 },  /* Blinky : coin NE */
    {  2,  0 },  /* Pinky  : coin NW */
    { 27, 30 },  /* Inky   : coin SE */
    {  0, 30 },  /* Clyde  : coin SW */
};

/* Alternance scatter/chase (secondes) — niveau 1 */
static const int SCATTER_CHASE_TIMES[] = { 7, 20, 7, 20, 5, 20, 5, 0 }; /* 0 = infini chase */

/* Distance euclidienne² entre deux cellules */
static int dist2(Cell a, Cell b) {
    int dx = a.x - b.x;
    int dy = a.y - b.y;
    return dx*dx + dy*dy;
}

/*
 * Choisit la meilleure direction vers target depuis pos.
 * can_use_door : 1 uniquement pour les fantômes en mode EATEN.
 */
static Direction best_direction(Game *g, Pos pos, Direction current_dir, Cell target, int can_use_door) {
    Direction dirs[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };
    Direction best = DIR_NONE;
    int best_dist = 0x7FFFFFFF;

    for (int i = 0; i < 4; i++) {
        Direction d = dirs[i];
        Direction opposite = (Direction)((current_dir + 2) % 4);
        if (d == opposite) continue;

        /* Utilise can_use_door — était toujours 1 avant, ce qui faisait entrer
           les fantômes dans la ghost-house depuis l'extérieur.              */
        if (!maze_can_move(g, pos.x, pos.y, d, can_use_door)) continue;

        float nx = pos.x, ny = pos.y;
        switch (d) {
            case DIR_RIGHT: nx += CELL_SIZE; break;
            case DIR_LEFT:  nx -= CELL_SIZE; break;
            case DIR_DOWN:  ny += CELL_SIZE; break;
            case DIR_UP:    ny -= CELL_SIZE; break;
            default: break;
        }
        if (nx < 0)                      nx += MAZE_COLS * CELL_SIZE;
        if (nx >= MAZE_COLS * CELL_SIZE) nx -= MAZE_COLS * CELL_SIZE;

        Cell next_c = pos_to_cell(nx, ny);
        int d2 = dist2(next_c, target);
        if (d2 < best_dist) {
            best_dist = d2;
            best = d;
        }
    }
    if (best == DIR_NONE) {
        Direction opposite = (Direction)((current_dir + 2) % 4);
        if (maze_can_move(g, pos.x, pos.y, opposite, can_use_door))
            best = opposite;
    }
    return best;
}

Cell ghost_scatter_target(GhostId id) {
    return SCATTER_TARGET[id];
}

void ghosts_init(Game *g) {
    for (int i = 0; i < 4; i++) {
        Ghost *gh = &g->ghosts[i];
        gh->id         = (GhostId)i;
        Pos p          = cell_to_pos(GHOST_START_COL[i], GHOST_START_ROW[i]);
        gh->pos        = p;
        gh->dir        = (i == 0) ? DIR_LEFT : DIR_UP;
        gh->speed      = (float)GHOST_SPEED * CELL_SIZE / 1000.0f;
        gh->anim_frame = 0;
        gh->anim_timer = 0;
        gh->mode_timer = 0;
        gh->dot_counter= 0;
        gh->flash_timer= 0;
        gh->flash_on   = 0;
        gh->score_shown= 0;
        gh->score_timer= 0;

        /* Blinky commence dehors, les autres dans la maison */
        if (i == BLINKY) {
            gh->mode     = GHOST_SCATTER;
            gh->in_house = 0;
            gh->pos      = cell_to_pos(13, 11);
            gh->dir      = DIR_LEFT;
        } else {
            gh->mode     = GHOST_HOUSE;
            gh->in_house = 1;
        }
        gh->prev_mode = gh->mode;
        gh->target    = ghost_scatter_target(gh->id);
    }
    g->scatter_chase_phase = 0;
    g->scatter_chase_timer = 0;
    g->use_global_dot_counter = 0;
    g->global_dot_counter = 0;
}

/* Logique de release depuis la ghost-house */
static void update_ghost_release(Game *g, Ghost *gh) {
    /* Seuils de dots pour niveau 1 */
    static const int RELEASE_THRESHOLD[4] = { 0, 0, 30, 60 };

    if (gh->mode != GHOST_HOUSE) return;

    int threshold = RELEASE_THRESHOLD[gh->id];
    if (g->use_global_dot_counter) {
        if ((int)g->global_dot_counter >= threshold) {
            gh->mode = GHOST_LEAVING;
        }
    } else {
        if (gh->dot_counter >= threshold) {
            gh->mode = GHOST_LEAVING;
        }
    }
}

/* Mouvement dans la ghost-house (oscillation verticale) */
static void move_in_house(Ghost *gh, Uint32 dt) {
    float dist = gh->speed * dt * 0.5f;
    Pos center = cell_to_pos(13, 14);
    if (gh->id == INKY)  center = cell_to_pos(11, 14);
    if (gh->id == CLYDE) center = cell_to_pos(15, 14);

    if (gh->dir == DIR_UP) {
        gh->pos.y -= dist;
        if (gh->pos.y <= center.y - CELL_SIZE)
            gh->dir = DIR_DOWN;
    } else {
        gh->pos.y += dist;
        if (gh->pos.y >= center.y + CELL_SIZE)
            gh->dir = DIR_UP;
    }
}

/* Sortie de la ghost-house : Pinky sort au centre, les autres rejoignent le centre puis montent */
static void move_leaving_house(Ghost *gh, Uint32 dt) {
    float dist = gh->speed * dt;
    Pos door_pos = cell_to_pos(13, 11);
    Pos center_x_pos = cell_to_pos(13, gh->pos.y / CELL_SIZE);

    /* D'abord se centrer en X sur la colonne 13 */
    float tx = door_pos.x;
    if (fabsf(gh->pos.x - tx) > 1.0f) {
        if (gh->pos.x < tx)
            gh->pos.x += dist;
        else
            gh->pos.x -= dist;
        if (fabsf(gh->pos.x - tx) <= dist)
            gh->pos.x = tx;
        return;
    }
    gh->pos.x = tx;

    /* Puis monter jusqu'à la porte */
    gh->pos.y -= dist;
    gh->dir    = DIR_UP;
    if (gh->pos.y <= door_pos.y) {
        gh->pos   = door_pos;
        gh->mode  = GHOST_SCATTER;
        gh->dir   = DIR_LEFT;
        gh->in_house = 0;
    }
    (void)center_x_pos;
}

static Cell compute_target(Game *g, Ghost *gh) {
    Cell pac_cell = pos_to_cell(g->pac.pos.x, g->pac.pos.y);

    switch (gh->id) {
        case BLINKY:
            return pac_cell;

        case PINKY: {
            Cell t = pac_cell;
            switch (g->pac.dir) {
                case DIR_RIGHT: t.x += 4; break;
                case DIR_LEFT:  t.x -= 4; break;
                case DIR_DOWN:  t.y += 4; break;
                case DIR_UP:    t.y -= 4; t.x -= 4; break; /* bug original Namco */
                default: break;
            }
            return t;
        }

        case INKY: {
            /* 2 cases devant Pac-Man */
            Cell pivot = pac_cell;
            switch (g->pac.dir) {
                case DIR_RIGHT: pivot.x += 2; break;
                case DIR_LEFT:  pivot.x -= 2; break;
                case DIR_DOWN:  pivot.y += 2; break;
                case DIR_UP:    pivot.y -= 2; pivot.x -= 2; break;
                default: break;
            }
            Cell blinky_c = pos_to_cell(g->ghosts[BLINKY].pos.x, g->ghosts[BLINKY].pos.y);
            Cell t;
            t.x = pivot.x + (pivot.x - blinky_c.x);
            t.y = pivot.y + (pivot.y - blinky_c.y);
            return t;
        }

        case CLYDE: {
            Cell clyde_c = pos_to_cell(gh->pos.x, gh->pos.y);
            if (dist2(clyde_c, pac_cell) > 64) /* > 8 cases */
                return pac_cell;
            else
                return SCATTER_TARGET[CLYDE];
        }
    }
    return pac_cell;
}

/*
 * Choisit la prochaine direction depuis le centre exact de cellule (cx, cy).
 * can_use_door : vrai seulement pour un fantôme EATEN qui rentre dans la maison.
 */
static void ghost_choose_dir(Game *g, Ghost *gh, float cx, float cy, int can_use_door) {
    gh->pos.x = cx;
    gh->pos.y = cy;

    Direction new_dir;

    if (gh->mode == GHOST_FRIGHTENED) {
        Direction dirs[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };
        Direction opposite = (Direction)((gh->dir + 2) % 4);
        Direction valid[4]; int nv = 0;
        for (int i = 0; i < 4; i++) {
            if (dirs[i] == opposite) continue;
            if (maze_can_move(g, cx, cy, dirs[i], 0)) /* pas de porte */
                valid[nv++] = dirs[i];
        }
        new_dir = (nv > 0) ? valid[rand() % nv] : opposite;
    } else {
        if (gh->mode == GHOST_SCATTER)
            gh->target = ghost_scatter_target(gh->id);
        else if (gh->mode == GHOST_CHASE)
            gh->target = compute_target(g, gh);
        else if (gh->mode == GHOST_EATEN) {
            Cell home = { 13, 11 };
            gh->target = home;
        }
        new_dir = best_direction(g, gh->pos, gh->dir, gh->target, can_use_door);
        if (new_dir == DIR_NONE) new_dir = gh->dir;
    }
    gh->dir = new_dir;
}

static void move_ghost(Game *g, Ghost *gh, Uint32 dt) {
    float remaining = gh->speed * dt;
    int can_door = (gh->mode == GHOST_EATEN);

    while (remaining > 0.001f) {
        /* Centre de la cellule courante */
        int col = (int)(gh->pos.x / CELL_SIZE);
        int row = (int)(gh->pos.y / CELL_SIZE);
        float cx = col * CELL_SIZE + CELL_SIZE / 2.0f;
        float cy = row * CELL_SIZE + CELL_SIZE / 2.0f;

        /*
         * Distance signée vers le centre DANS la direction de déplacement.
         * Positive  → centre encore devant nous.
         * Nulle     → exactement au centre.
         * Négative  → centre déjà dépassé (fantôme a avancé au-delà).
         *
         * On ne snape JAMAIS en arrière (to_center < 0) : on calcule
         * directement la distance jusqu'au prochain centre de cellule.
         */
        float to_center;
        switch (gh->dir) {
            case DIR_RIGHT: to_center = cx - gh->pos.x; break;
            case DIR_LEFT:  to_center = gh->pos.x - cx; break;
            case DIR_DOWN:  to_center = cy - gh->pos.y; break;
            case DIR_UP:    to_center = gh->pos.y - cy; break;
            default:        to_center = 0.0f; remaining = 0.0f; continue;
        }

        float step;

        if (to_center > 0.001f) {
            /*
             * Centre encore devant nous.
             * On avance jusqu'au centre (ou le reste de distance si insuffisant).
             */
            if (!maze_can_move(g, gh->pos.x, gh->pos.y, gh->dir, can_door)) {
                /* Mur devant avant le centre — snap au centre courant et rechoisir */
                gh->pos.x = cx;
                gh->pos.y = cy;
                ghost_choose_dir(g, gh, cx, cy, can_door);
                /* On repart depuis le centre au prochain tour de boucle */
                continue;
            }
            step = (remaining < to_center) ? remaining : to_center;
            remaining -= step;
        } else {
            /*
             * Au centre (to_center ≈ 0) ou légèrement dépassé (to_center < 0).
             * On snape sur le centre, on choisit la direction, puis on calcule
             * la distance jusqu'au PROCHAIN centre (une cellule en avant).
             */
            gh->pos.x = cx;
            gh->pos.y = cy;
            ghost_choose_dir(g, gh, cx, cy, can_door);
            can_door = (gh->mode == GHOST_EATEN); /* recalcul après changement potentiel */

            if (!maze_can_move(g, gh->pos.x, gh->pos.y, gh->dir, can_door))
                break; /* bloqué partout — on abandonne ce tick */

            /* Distance jusqu'au prochain centre (une cellule dans la nouvelle direction) */
            float next_cx, next_cy;
            switch (gh->dir) {
                case DIR_RIGHT: next_cx = cx + CELL_SIZE; next_cy = cy; break;
                case DIR_LEFT:  next_cx = cx - CELL_SIZE; next_cy = cy; break;
                case DIR_DOWN:  next_cx = cx; next_cy = cy + CELL_SIZE; break;
                case DIR_UP:    next_cx = cx; next_cy = cy - CELL_SIZE; break;
                default:        next_cx = cx; next_cy = cy; break;
            }
            float to_next;
            switch (gh->dir) {
                case DIR_RIGHT: to_next = next_cx - gh->pos.x; break;
                case DIR_LEFT:  to_next = gh->pos.x - next_cx; break;
                case DIR_DOWN:  to_next = next_cy - gh->pos.y; break;
                case DIR_UP:    to_next = gh->pos.y - next_cy; break;
                default:        to_next = CELL_SIZE; break;
            }
            if (to_next <= 0) to_next = (float)CELL_SIZE;

            step = (remaining < to_next) ? remaining : to_next;
            remaining -= step;
        }

        /* Déplacement */
        switch (gh->dir) {
            case DIR_RIGHT: gh->pos.x += step; break;
            case DIR_LEFT:  gh->pos.x -= step; break;
            case DIR_DOWN:  gh->pos.y += step; break;
            case DIR_UP:    gh->pos.y -= step; break;
            default: break;
        }

        /* Tunnel wrap */
        if (gh->pos.x < 0)                      gh->pos.x += MAZE_COLS * CELL_SIZE;
        if (gh->pos.x >= MAZE_COLS * CELL_SIZE) gh->pos.x -= MAZE_COLS * CELL_SIZE;
    }
}

void ghost_set_frightened(Game *g) {
    for (int i = 0; i < 4; i++) {
        Ghost *gh = &g->ghosts[i];
        if (gh->mode == GHOST_SCATTER || gh->mode == GHOST_CHASE) {
            gh->prev_mode = gh->mode;
            gh->mode = GHOST_FRIGHTENED;
            gh->mode_timer = 0;
            /* Inversion de direction */
            gh->dir = (gh->dir + 2) % 4;
        }
    }
    g->energizer_active = 1;
    g->energizer_timer  = 0;
}

void ghost_eaten(Game *g, int idx) {
    Ghost *gh = &g->ghosts[idx];
    int pts = 200 * g->ghost_eaten_combo;
    g->score += pts;
    if (g->score > g->high_score) g->high_score = g->score;
    g->ghost_eaten_combo *= 2;
    gh->mode       = GHOST_EATEN;
    gh->mode_timer = 0;
    gh->speed      = (float)GHOST_SPEED * CELL_SIZE / 1000.0f * 2.0f; /* plus rapide */
    gh->score_shown = pts;
    gh->score_timer = 0;
}

/* Retourne vrai si Pac-Man et le fantôme se touchent */
static int collides_with_pac(Pacman *pac, Ghost *gh) {
    float dx = pac->pos.x - gh->pos.x;
    float dy = pac->pos.y - gh->pos.y;
    float d2 = dx*dx + dy*dy;
    float threshold = CELL_SIZE * 0.75f;
    return d2 < threshold * threshold;
}

void ghosts_update(Game *g, Uint32 dt) {
    /* Alternance scatter/chase global */
    if (g->scatter_chase_phase < 8) {
        int phase_time = SCATTER_CHASE_TIMES[g->scatter_chase_phase];
        if (phase_time > 0) {
            g->scatter_chase_timer += dt;
            if (g->scatter_chase_timer >= (Uint32)(phase_time * 1000)) {
                g->scatter_chase_timer = 0;
                g->scatter_chase_phase++;
                /* Basculer scatter/chase pour les fantômes actifs */
                for (int i = 0; i < 4; i++) {
                    Ghost *gh = &g->ghosts[i];
                    if (gh->mode == GHOST_SCATTER)
                        gh->mode = GHOST_CHASE;
                    else if (gh->mode == GHOST_CHASE)
                        gh->mode = GHOST_SCATTER;
                }
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        Ghost *gh = &g->ghosts[i];

        /* Mise à jour mode timer */
        if (gh->mode == GHOST_FRIGHTENED) {
            gh->mode_timer += dt;
            /* Clignotement sur les 2 dernières secondes */
            if (gh->mode_timer > FRIGHTENED_DURATION - 2000) {
                gh->flash_timer += dt;
                if (gh->flash_timer >= 250) {
                    gh->flash_timer = 0;
                    gh->flash_on = !gh->flash_on;
                }
            } else {
                gh->flash_on = 0;
            }
            if (gh->mode_timer >= FRIGHTENED_DURATION) {
                gh->mode = gh->prev_mode;
                gh->mode_timer = 0;
                gh->flash_on = 0;
                gh->speed = (float)GHOST_SPEED * CELL_SIZE / 1000.0f;
            }
        }

        if (gh->mode == GHOST_EATEN) {
            /* Fantôme en route vers la ghost-house */
            Cell home = { 13, 11 };
            Cell current = pos_to_cell(gh->pos.x, gh->pos.y);
            if (current.x == home.x && current.y == home.y) {
                gh->mode = GHOST_HOUSE;
                gh->in_house = 1;
                gh->mode_timer = 0;
                gh->dot_counter = 0;
                gh->speed = (float)GHOST_SPEED * CELL_SIZE / 1000.0f;
                Pos hp = cell_to_pos(GHOST_START_COL[i], GHOST_START_ROW[i]);
                gh->pos = hp;
            }
        }

        /* Score popup timer */
        if (gh->score_timer > 0 || gh->score_shown > 0) {
            gh->score_timer += dt;
            if (gh->score_timer >= 1000) {
                gh->score_shown = 0;
                gh->score_timer = 0;
            }
        }

        /* Release logic */
        update_ghost_release(g, gh);

        /* Mouvement */
        switch (gh->mode) {
            case GHOST_HOUSE:
                move_in_house(gh, dt);
                break;
            case GHOST_LEAVING:
                move_leaving_house(gh, dt);
                break;
            case GHOST_SCATTER:
            case GHOST_CHASE:
            case GHOST_FRIGHTENED:
            case GHOST_EATEN:
                move_ghost(g, gh, dt);
                break;
        }

        /* Animation */
        gh->anim_timer += dt;
        if (gh->anim_timer >= 120) {
            gh->anim_timer = 0;
            gh->anim_frame = (gh->anim_frame + 1) % 2;
        }

        /* Collision avec Pac-Man */
        if (!g->pac.dead && collides_with_pac(&g->pac, gh)) {
            if (gh->mode == GHOST_FRIGHTENED) {
                ghost_eaten(g, i);
            } else if (gh->mode != GHOST_EATEN && gh->mode != GHOST_HOUSE && gh->mode != GHOST_LEAVING) {
                /* Pac-Man meurt */
                pacman_die(&g->pac);
                g->state = GS_DYING;
                g->state_timer = 0;
                return;
            }
        }
    }
}
