/*
 * sprites.c — Rendu par dessin vectoriel SDL2 (sans image BMP externe)
 *
 * Tous les sprites sont dessinés en pur SDL2 primitives (rectangles, pixels)
 * pour rester autonome. Le style est fidèle à la palette originale Pac-Man.
 */
#include "main.h"

/* ---- Palette de couleurs ---- */
static SDL_Color C_BLACK   = {   0,   0,   0, 255 };
static SDL_Color C_YELLOW  = { 255, 255,   0, 255 };
static SDL_Color C_WHITE   = { 255, 255, 255, 255 };
static SDL_Color C_BLUE_W  = {  33,  33, 255, 255 }; /* mur                 */
static SDL_Color C_DOT     = { 255, 184, 255, 255 };
static SDL_Color C_RED     = { 255,   0,   0, 255 };
static SDL_Color C_PINK    = { 255, 184, 255, 255 };
static SDL_Color C_CYAN    = {   0, 255, 255, 255 };
static SDL_Color C_ORANGE  = { 255, 184,  82, 255 };
static SDL_Color C_FRIGHT  = {  33,  33, 255, 255 }; /* fantôme effrayé     */
static SDL_Color C_FRIGHT2 = { 255, 255, 255, 255 }; /* clignotement        */
static SDL_Color C_EYES    = { 255, 255, 255, 255 };
static SDL_Color C_PUPIL   = {  33,  33, 255, 255 };
static SDL_Color C_DOOR    = { 255, 184, 255, 255 };

static void set_color(SDL_Renderer *ren, SDL_Color c) {
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
}

static void fill_rect(SDL_Renderer *ren, int x, int y, int w, int h, SDL_Color c) {
    set_color(ren, c);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderFillRect(ren, &r);
}

/* ---- Dessin des murs : style arrondi simulé par segments ---- */
#define W CELL_SIZE

/*
 * draw_wall_cell : dessine un segment de mur en détectant les voisins
 * pour créer l'effet de "tubes" arrondis de l'original.
 */
static void draw_wall_cell(SDL_Renderer *ren, Game *g, int col, int row) {
    int x = col * W;
    int y = row * W;
    int th = 3; /* épaisseur du tube                                          */

    /* Murs voisins */
    int up    = maze_is_wall(g, col,   row-1) || maze_is_ghost_door(g, col, row-1);
    int down  = maze_is_wall(g, col,   row+1) || maze_is_ghost_door(g, col, row+1);
    int left  = maze_is_wall(g, col-1, row)   || maze_is_ghost_door(g, col-1, row);
    int right = maze_is_wall(g, col+1, row)   || maze_is_ghost_door(g, col+1, row);

    int cx = x + W/2 - th/2;
    int cy = y + W/2 - th/2;

    /* Segment horizontal */
    if (left)  fill_rect(ren, x,    cy, W/2+th, th, C_BLUE_W);
    if (right) fill_rect(ren, cx,   cy, W/2+th, th, C_BLUE_W);

    /* Segment vertical */
    if (up)    fill_rect(ren, cx, y,    th, W/2+th, C_BLUE_W);
    if (down)  fill_rect(ren, cx, cy,   th, W/2+th, C_BLUE_W);

    /* Centre (carré) si connecté */
    if ((up || down) && (left || right))
        fill_rect(ren, cx, cy, th, th, C_BLUE_W);

    /* Cellule isolée = carré plein */
    if (!up && !down && !left && !right)
        fill_rect(ren, cx-1, cy-1, th+2, th+2, C_BLUE_W);

    /* Coins arrondis : si deux directions adjacentes, on comble */
    if (up && right && !maze_is_wall(g, col+1, row-1))
        fill_rect(ren, cx+th, y, W/2-th+1, W/2-th, C_BLACK); /* négatif */

    (void)down; (void)left;
}

void draw_maze(SDL_Renderer *ren, Game *g) {
    /* Fond noir */
    fill_rect(ren, 0, 0, SCREEN_W, MAZE_ROWS * CELL_SIZE, C_BLACK);

    for (int row = 0; row < MAZE_ROWS; row++) {
        for (int col = 0; col < MAZE_COLS; col++) {
            int cell = g->maze[row][col];
            int x = col * W;
            int y = row * W;

            switch (cell) {
                case CELL_WALL:
                    draw_wall_cell(ren, g, col, row);
                    break;
                case CELL_DOT:
                    fill_rect(ren, x + W/2 - 1, y + W/2 - 1, 3, 3, C_DOT);
                    break;
                case CELL_ENERGIZER:
                    /* Clignotement : allumé si timer pair */
                    {
                        Uint32 t = SDL_GetTicks();
                        if ((t / 300) % 2 == 0)
                            fill_rect(ren, x + W/2 - 3, y + W/2 - 3, 7, 7, C_DOT);
                    }
                    break;
                case CELL_GHOST_DOOR:
                    fill_rect(ren, x, y + W/2 - 1, W, 3, C_DOOR);
                    break;
                default:
                    break;
            }
        }
    }
}

/* ---- Pac-Man ---- */
/*
 * Pac-Man est dessiné comme un cercle avec une bouche triangulaire.
 * 4 frames d'animation : bouche fermée → ouverte → fermée (ping-pong)
 */
static void draw_circle_sector(SDL_Renderer *ren, int cx, int cy, int r,
                                int start_deg, int end_deg, SDL_Color c) {
    set_color(ren, c);
    /* Remplissage par scan-lines */
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx*dx + dy*dy <= r*r) {
                /* Exclure le secteur de bouche */
                double angle_deg = atan2(dy, dx) * 180.0 / 3.14159265;
                if (angle_deg < 0) angle_deg += 360.0;
                int in_mouth = 0;
                if (start_deg <= end_deg) {
                    in_mouth = (angle_deg >= start_deg && angle_deg <= end_deg);
                } else {
                    in_mouth = (angle_deg >= start_deg || angle_deg <= end_deg);
                }
                if (!in_mouth)
                    SDL_RenderDrawPoint(ren, cx + dx, cy + dy);
            }
        }
    }
}

void draw_pacman(SDL_Renderer *ren, Pacman *p) {
    if (p->dead && p->dead_frame > 0) {
        /* Animation de mort : le cercle se "ferme" */
        int cx = (int)p->pos.x;
        int cy = (int)p->pos.y + 0; /* offset pour être dans le HUD-offset */
        int r  = CELL_SIZE/2 - 1;
        /* angle de bouche qui s'ouvre de plus en plus */
        int mouth_angle = p->dead_frame * 16;
        if (mouth_angle > 180) mouth_angle = 180;
        draw_circle_sector(ren, cx, cy, r, 360 - mouth_angle/2, mouth_angle/2, C_YELLOW);
        return;
    }

    int cx = (int)p->pos.x;
    int cy = (int)p->pos.y;
    int r  = CELL_SIZE/2 - 1;

    /* Angle de bouche selon frame d'animation */
    static const int MOUTH_ANGLES[] = { 5, 20, 40, 20 }; /* demi-angle */
    int half_mouth = MOUTH_ANGLES[p->anim_frame % 4];

    /* Rotation selon direction */
    int base_angle = 0;
    switch (p->dir) {
        case DIR_RIGHT: base_angle = 0;   break;
        case DIR_DOWN:  base_angle = 90;  break;
        case DIR_LEFT:  base_angle = 180; break;
        case DIR_UP:    base_angle = 270; break;
        default:        base_angle = 0;   break;
    }

    int mouth_start = (base_angle - half_mouth + 360) % 360;
    int mouth_end   = (base_angle + half_mouth) % 360;

    draw_circle_sector(ren, cx, cy, r, mouth_start, mouth_end, C_YELLOW);
    /* Oeil */
    if (p->dir == DIR_UP || p->dir == DIR_DOWN || p->dir == DIR_LEFT || p->dir == DIR_RIGHT) {
        fill_rect(ren, cx - 1, cy - r + 2, 3, 2, C_WHITE);
    }
}

/* ---- Fantômes ---- */
static SDL_Color ghost_body_color(GhostId id) {
    switch (id) {
        case BLINKY: return C_RED;
        case PINKY:  return C_PINK;
        case INKY:   return C_CYAN;
        case CLYDE:  return C_ORANGE;
    }
    return C_WHITE;
}

static void draw_ghost_eyes(SDL_Renderer *ren, int cx, int cy, Direction dir) {
    /* Deux yeux blancs avec pupille bleue */
    int ex1 = cx - 3, ex2 = cx + 2;
    int ey  = cy - 2;

    fill_rect(ren, ex1, ey, 4, 5, C_EYES);
    fill_rect(ren, ex2, ey, 4, 5, C_EYES);

    int px = 0, py = 0;
    switch (dir) {
        case DIR_RIGHT: px =  2; py = 0; break;
        case DIR_LEFT:  px = -1; py = 0; break;
        case DIR_DOWN:  px =  0; py = 2; break;
        case DIR_UP:    px =  0; py =-1; break;
        default: break;
    }
    fill_rect(ren, ex1 + 1 + px, ey + 1 + py, 2, 3, C_PUPIL);
    fill_rect(ren, ex2 + 1 + px, ey + 1 + py, 2, 3, C_PUPIL);
}

void draw_ghost(SDL_Renderer *ren, Ghost *gh, int frightened_flash) {
    int cx = (int)gh->pos.x;
    int cy = (int)gh->pos.y;
    int r  = CELL_SIZE/2 - 1;

    SDL_Color body_col;
    int is_eaten = (gh->mode == GHOST_EATEN);

    if (is_eaten) {
        /* Seulement les yeux */
        draw_ghost_eyes(ren, cx, cy, gh->dir);
        return;
    }

    if (gh->mode == GHOST_FRIGHTENED) {
        body_col = (frightened_flash && gh->flash_on) ? C_FRIGHT2 : C_FRIGHT;
    } else {
        body_col = ghost_body_color(gh->id);
    }

    /* Corps : demi-cercle haut + rectangle bas */
    set_color(ren, body_col);
    for (int dy = -r; dy <= 0; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx*dx + dy*dy <= r*r)
                SDL_RenderDrawPoint(ren, cx + dx, cy + dy);
        }
    }
    /* Bas rectangulaire */
    SDL_Rect body = { cx - r, cy, r*2+1, r };
    SDL_RenderFillRect(ren, &body);

    /* Bas dentelé (3 dents) */
    int tooth_w = (r*2) / 3;
    for (int t = 0; t < 3; t++) {
        int tx = cx - r + t * tooth_w;
        int ty = cy + r;
        if ((gh->anim_frame + t) % 2 == 0)
            fill_rect(ren, tx, ty, tooth_w, 3, C_BLACK);
    }

    /* Yeux */
    if (gh->mode != GHOST_FRIGHTENED) {
        draw_ghost_eyes(ren, cx, cy, gh->dir);
    } else {
        /* Yeux effrayés : deux points blancs */
        fill_rect(ren, cx - 4, cy - 3, 3, 3, C_FRIGHT2);
        fill_rect(ren, cx + 1, cy - 3, 3, 3, C_FRIGHT2);
        /* Bouche zig-zag */
        for (int zx = -4; zx <= 4; zx++) {
            int zy = (zx % 2 == 0) ? 2 : 4;
            SDL_RenderDrawPoint(ren, cx + zx, cy + zy);
        }
    }

    /* Score popup si fantôme vient d'être mangé */
    if (gh->score_shown > 0 && gh->score_timer > 0 && gh->score_timer < 1000) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", gh->score_shown);
        SDL_Color sc = C_CYAN;
        draw_text(ren, buf, cx - 8, cy - 4, sc);
    }
}

/* ---- Fruit ---- */
static void draw_cherry(SDL_Renderer *ren, int cx, int cy) {
    SDL_Color red    = { 255,   0,   0, 255 };
    SDL_Color green  = {   0, 255,   0, 255 };
    SDL_Color stem   = {  80, 160,  80, 255 };
    fill_rect(ren, cx - 3, cy,     6, 6, red);
    fill_rect(ren, cx + 3, cy - 2, 6, 6, red);
    fill_rect(ren, cx - 1, cy - 3, 2, 4, stem);
    fill_rect(ren, cx + 5, cy - 5, 2, 4, stem);
    fill_rect(ren, cx + 2, cy - 5, 3, 2, stem);
    fill_rect(ren, cx,     cy + 1, 2, 2, green);
    fill_rect(ren, cx + 4, cy - 1, 2, 2, green);
}

static void draw_strawberry(SDL_Renderer *ren, int cx, int cy) {
    SDL_Color red   = { 220,  30,  30, 255 };
    SDL_Color green = {   0, 200,   0, 255 };
    SDL_Color white = { 255, 255, 255, 255 };
    fill_rect(ren, cx - 4, cy - 2, 9, 8, red);
    fill_rect(ren, cx - 2, cy - 4, 5, 2, green);
    /* Seeds */
    fill_rect(ren, cx - 2, cy,     2, 2, white);
    fill_rect(ren, cx + 1, cy - 1, 2, 2, white);
    fill_rect(ren, cx,     cy + 3, 2, 2, white);
    fill_rect(ren, cx + 3, cy + 2, 2, 2, white);
}

void draw_fruit(SDL_Renderer *ren, Fruit *f) {
    if (!f->active) return;
    int cx = f->cell.x * CELL_SIZE + CELL_SIZE/2;
    int cy = f->cell.y * CELL_SIZE + CELL_SIZE/2;

    switch (f->type) {
        case 0: draw_cherry(ren, cx, cy); break;
        case 1: draw_strawberry(ren, cx, cy); break;
        default: {
            /* Générique : carré coloré */
            SDL_Color colors[] = {
                {255, 165, 0, 255}, {255, 0, 0, 255},
                {0, 255, 0, 255}, {255, 255, 0, 255},
                {255, 0, 255, 255}, {0, 255, 255, 255},
                {255, 165, 0, 255},
            };
            int idx = f->type < 7 ? f->type : 6;
            fill_rect(ren, cx - 5, cy - 5, 11, 11, colors[idx]);
            break;
        }
    }

    /* Score popup */
    if (f->score_shown > 0) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", f->score_shown);
        draw_text(ren, buf, cx - 8, cy - 10, C_WHITE);
    }
}

/* ---- HUD ---- */
void draw_hud(SDL_Renderer *ren, Game *g) {
    int hud_y = MAZE_ROWS * CELL_SIZE;
    fill_rect(ren, 0, hud_y, SCREEN_W, HUD_HEIGHT, C_BLACK);

    /* Score */
    char buf[32];
    snprintf(buf, sizeof(buf), "SCORE");
    draw_text(ren, buf, 4, hud_y + 2, C_WHITE);
    snprintf(buf, sizeof(buf), "%d", g->score);
    draw_text(ren, buf, 4, hud_y + 14, C_WHITE);

    /* High Score */
    snprintf(buf, sizeof(buf), "HIGH SCORE");
    draw_text(ren, buf, SCREEN_W/2 - 40, hud_y + 2, C_WHITE);
    snprintf(buf, sizeof(buf), "%d", g->high_score);
    draw_text(ren, buf, SCREEN_W/2 - 16, hud_y + 14, C_WHITE);

    /* Niveau */
    snprintf(buf, sizeof(buf), "LVL %d", g->level);
    draw_text(ren, buf, SCREEN_W - 48, hud_y + 2, C_WHITE);

    /* Vies */
    draw_lives(ren, g->pac.lives, 4, hud_y + 28);
}

/* ---- Affichage des vies ---- */
void draw_lives(SDL_Renderer *ren, int lives, int x, int y) {
    for (int i = 0; i < lives; i++) {
        int cx = x + i * 18 + 8;
        int cy = y + 7;
        draw_circle_sector(ren, cx, cy, 6, 315, 45, C_YELLOW);
    }
}

/* ---- Texte bitmap simple (5x7) ---- */
/*
 * Police bitmap minimale 5x7 pour les caractères alphanumériques.
 * Chaque caractère est encodé sur 5 octets (colonnes), 7 bits par octet.
 */
static const unsigned char FONT5x7[96][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x00,0x00,0x5F,0x00,0x00}, /* '!' */
    {0x00,0x07,0x00,0x07,0x00}, /* '"' */
    {0x14,0x7F,0x14,0x7F,0x14}, /* '#' */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* '$' */
    {0x23,0x13,0x08,0x64,0x62}, /* '%' */
    {0x36,0x49,0x55,0x22,0x50}, /* '&' */
    {0x00,0x05,0x03,0x00,0x00}, /* ''' */
    {0x00,0x1C,0x22,0x41,0x00}, /* '(' */
    {0x00,0x41,0x22,0x1C,0x00}, /* ')' */
    {0x0A,0x04,0x1F,0x04,0x0A}, /* '*' */
    {0x08,0x08,0x3E,0x08,0x08}, /* '+' */
    {0x00,0x50,0x30,0x00,0x00}, /* ',' */
    {0x08,0x08,0x08,0x08,0x08}, /* '-' */
    {0x00,0x60,0x60,0x00,0x00}, /* '.' */
    {0x20,0x10,0x08,0x04,0x02}, /* '/' */
    {0x3E,0x51,0x49,0x45,0x3E}, /* '0' */
    {0x00,0x42,0x7F,0x40,0x00}, /* '1' */
    {0x42,0x61,0x51,0x49,0x46}, /* '2' */
    {0x21,0x41,0x45,0x4B,0x31}, /* '3' */
    {0x18,0x14,0x12,0x7F,0x10}, /* '4' */
    {0x27,0x45,0x45,0x45,0x39}, /* '5' */
    {0x3C,0x4A,0x49,0x49,0x30}, /* '6' */
    {0x01,0x71,0x09,0x05,0x03}, /* '7' */
    {0x36,0x49,0x49,0x49,0x36}, /* '8' */
    {0x06,0x49,0x49,0x29,0x1E}, /* '9' */
    {0x00,0x36,0x36,0x00,0x00}, /* ':' */
    {0x00,0x56,0x36,0x00,0x00}, /* ';' */
    {0x08,0x14,0x22,0x41,0x00}, /* '<' */
    {0x14,0x14,0x14,0x14,0x14}, /* '=' */
    {0x00,0x41,0x22,0x14,0x08}, /* '>' */
    {0x02,0x01,0x51,0x09,0x06}, /* '?' */
    {0x32,0x49,0x79,0x41,0x3E}, /* '@' */
    {0x7E,0x11,0x11,0x11,0x7E}, /* 'A' */
    {0x7F,0x49,0x49,0x49,0x36}, /* 'B' */
    {0x3E,0x41,0x41,0x41,0x22}, /* 'C' */
    {0x7F,0x41,0x41,0x22,0x1C}, /* 'D' */
    {0x7F,0x49,0x49,0x49,0x41}, /* 'E' */
    {0x7F,0x09,0x09,0x09,0x01}, /* 'F' */
    {0x3E,0x41,0x49,0x49,0x7A}, /* 'G' */
    {0x7F,0x08,0x08,0x08,0x7F}, /* 'H' */
    {0x00,0x41,0x7F,0x41,0x00}, /* 'I' */
    {0x20,0x40,0x41,0x3F,0x01}, /* 'J' */
    {0x7F,0x08,0x14,0x22,0x41}, /* 'K' */
    {0x7F,0x40,0x40,0x40,0x40}, /* 'L' */
    {0x7F,0x02,0x04,0x02,0x7F}, /* 'M' */
    {0x7F,0x04,0x08,0x10,0x7F}, /* 'N' */
    {0x3E,0x41,0x41,0x41,0x3E}, /* 'O' */
    {0x7F,0x09,0x09,0x09,0x06}, /* 'P' */
    {0x3E,0x41,0x51,0x21,0x5E}, /* 'Q' */
    {0x7F,0x09,0x19,0x29,0x46}, /* 'R' */
    {0x46,0x49,0x49,0x49,0x31}, /* 'S' */
    {0x01,0x01,0x7F,0x01,0x01}, /* 'T' */
    {0x3F,0x40,0x40,0x40,0x3F}, /* 'U' */
    {0x1F,0x20,0x40,0x20,0x1F}, /* 'V' */
    {0x3F,0x40,0x38,0x40,0x3F}, /* 'W' */
    {0x63,0x14,0x08,0x14,0x63}, /* 'X' */
    {0x07,0x08,0x70,0x08,0x07}, /* 'Y' */
    {0x61,0x51,0x49,0x45,0x43}, /* 'Z' */
    {0x00,0x7F,0x41,0x41,0x00}, /* '[' */
    {0x02,0x04,0x08,0x10,0x20}, /* '\' */
    {0x00,0x41,0x41,0x7F,0x00}, /* ']' */
    {0x04,0x02,0x01,0x02,0x04}, /* '^' */
    {0x40,0x40,0x40,0x40,0x40}, /* '_' */
    {0x00,0x01,0x02,0x04,0x00}, /* '`' */
    {0x20,0x54,0x54,0x54,0x78}, /* 'a' */
    {0x7F,0x48,0x44,0x44,0x38}, /* 'b' */
    {0x38,0x44,0x44,0x44,0x20}, /* 'c' */
    {0x38,0x44,0x44,0x48,0x7F}, /* 'd' */
    {0x38,0x54,0x54,0x54,0x18}, /* 'e' */
    {0x08,0x7E,0x09,0x01,0x02}, /* 'f' */
    {0x08,0x14,0x54,0x54,0x3C}, /* 'g' */
    {0x7F,0x08,0x04,0x04,0x78}, /* 'h' */
    {0x00,0x44,0x7D,0x40,0x00}, /* 'i' */
    {0x20,0x40,0x44,0x3D,0x00}, /* 'j' */
    {0x7F,0x10,0x28,0x44,0x00}, /* 'k' */
    {0x00,0x41,0x7F,0x40,0x00}, /* 'l' */
    {0x7C,0x04,0x18,0x04,0x78}, /* 'm' */
    {0x7C,0x08,0x04,0x04,0x78}, /* 'n' */
    {0x38,0x44,0x44,0x44,0x38}, /* 'o' */
    {0x7C,0x14,0x14,0x14,0x08}, /* 'p' */
    {0x08,0x14,0x14,0x18,0x7C}, /* 'q' */
    {0x7C,0x08,0x04,0x04,0x08}, /* 'r' */
    {0x48,0x54,0x54,0x54,0x20}, /* 's' */
    {0x04,0x3F,0x44,0x40,0x20}, /* 't' */
    {0x3C,0x40,0x40,0x40,0x7C}, /* 'u' */
    {0x1C,0x20,0x40,0x20,0x1C}, /* 'v' */
    {0x3C,0x40,0x30,0x40,0x3C}, /* 'w' */
    {0x44,0x28,0x10,0x28,0x44}, /* 'x' */
    {0x0C,0x50,0x50,0x50,0x3C}, /* 'y' */
    {0x44,0x64,0x54,0x4C,0x44}, /* 'z' */
    {0x00,0x08,0x36,0x41,0x00}, /* '{' */
    {0x00,0x00,0x7F,0x00,0x00}, /* '|' */
    {0x00,0x41,0x36,0x08,0x00}, /* '}' */
    {0x08,0x04,0x08,0x10,0x08}, /* '~' */
    {0x00,0x00,0x00,0x00,0x00}, /* DEL */
};

/* draw_text_s : police bitmap avec facteur d'échelle (scale=1 → 5×7 px) */
void draw_text_s(SDL_Renderer *ren, const char *txt, int x, int y, SDL_Color col, int scale) {
    set_color(ren, col);
    int ox = x;
    while (*txt) {
        unsigned char ch = (unsigned char)*txt;
        if (ch >= 32 && ch < 128) {
            const unsigned char *glyph = FONT5x7[ch - 32];
            for (int ci = 0; ci < 5; ci++) {
                for (int ri = 0; ri < 7; ri++) {
                    if (glyph[ci] & (1 << ri)) {
                        SDL_Rect px = { ox + ci * scale, y + ri * scale, scale, scale };
                        SDL_RenderFillRect(ren, &px);
                    }
                }
            }
        }
        ox += (5 + 1) * scale;
        txt++;
    }
}

void draw_text(SDL_Renderer *ren, const char *txt, int x, int y, SDL_Color col) {
    draw_text_s(ren, txt, x, y, col, 2);
}

void draw_score_popup(SDL_Renderer *ren, int score, int x, int y) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", score);
    draw_text(ren, buf, x - 8, y - 4, C_CYAN);
}

void draw_ready(SDL_Renderer *ren) {
    SDL_Color yellow = { 255, 255, 0, 255 };
    int tw = 6 * 6 * 2;  /* "READY!" = 6 chars × 6px × scale 2 */
    draw_text(ren, "READY!", SCREEN_W/2 - tw/2, 23 * CELL_SIZE + 4, yellow);
}

void draw_game_over(SDL_Renderer *ren) {
    SDL_Color red   = { 255,   0,   0, 255 };
    SDL_Color white = { 255, 255, 255, 255 };
    SDL_Color grey  = { 160, 160, 160, 255 };
    int tw9  = 9  * 6 * 2;
    int tw10 = 10 * 6 * 2;
    int tw11 = 11 * 6 * 2;
    draw_text(ren, "GAME OVER",    SCREEN_W/2 - tw9/2,  17 * CELL_SIZE,      red);
    draw_text(ren, "PRESS ENTER",  SCREEN_W/2 - tw11/2, 17 * CELL_SIZE + 18, white);
    draw_text(ren, "TO PLAY AGAIN",SCREEN_W/2 - tw10/2, 17 * CELL_SIZE + 36, grey);
}

/* ---- Ecran d'accueil ---- */
void draw_attract(SDL_Renderer *ren, Game *g) {
    SDL_Color yellow  = { 255, 255,   0, 255 };
    SDL_Color white   = { 255, 255, 255, 255 };
    SDL_Color cyan    = {   0, 255, 255, 255 };
    SDL_Color red_c   = { 255,   0,   0, 255 };
    SDL_Color pink_c  = { 255, 184, 255, 255 };
    SDL_Color orange_c= { 255, 184,  82, 255 };
    SDL_Color grey    = { 160, 160, 160, 255 };

    /* ---- Ligne 1 : "1 UP" / "HIGH SCORE" ---- */
    draw_text_s(ren, "1 UP",       8,  2, white, 2);
    draw_text_s(ren, "HIGH SCORE", SCREEN_W/2 - 10*6, 2, white, 2);

    char buf[32];
    snprintf(buf, sizeof(buf), "%d", 0);
    draw_text_s(ren, buf, 20, 16, white, 2);
    snprintf(buf, sizeof(buf), "%d", g->high_score > 0 ? g->high_score : 0);
    draw_text_s(ren, buf, SCREEN_W/2, 16, white, 2);

    /* ---- Titre "PAC-MAN" (scale 4) ---- */
    {
        int tw = 7 * 6 * 4;
        draw_text_s(ren, "PAC-MAN", SCREEN_W/2 - tw/2, 50, yellow, 4);
    }

    /* ---- Scores précédents ---- */
    int has_scores = 0;
    for (int i = 0; i < SCORE_HISTORY_SIZE; i++)
        if (g->score_history[i] > 0) { has_scores = 1; break; }

    if (has_scores) {
        int ty = 110;
        draw_text_s(ren, "- SCORES -", SCREEN_W/2 - 10*6, ty, cyan, 2);
        ty += 18;
        for (int i = 0; i < SCORE_HISTORY_SIZE; i++) {
            if (g->score_history[i] <= 0) break;
            char medal[3] = { (char)('1' + i), '.', 0 };
            snprintf(buf, sizeof(buf), "%d", g->score_history[i]);
            SDL_Color mc = (i == 0) ? yellow : white;
            draw_text_s(ren, medal, SCREEN_W/2 - 60, ty, mc, 2);
            draw_text_s(ren, buf,   SCREEN_W/2 - 36, ty, mc, 2);
            ty += 16;
        }
    } else {
        /* Pas encore de score : afficher le tableau des personnages */
        int ty = 110;
        draw_text_s(ren, "CHARACTER / NICKNAME", SCREEN_W/2 - 20*6, ty, white, 2);
        ty += 22;

        /* Blinky */
        Ghost gh; gh.id = BLINKY; gh.mode = GHOST_SCATTER;
        gh.pos.x = (float)(SCREEN_W/2 - 60); gh.pos.y = (float)(ty + 6);
        gh.dir = DIR_RIGHT; gh.anim_frame = 0; gh.score_shown = 0; gh.score_timer = 0;
        draw_ghost(ren, &gh, 0);
        draw_text_s(ren, "-SHADOW-  BLINKY", SCREEN_W/2 - 36, ty, red_c, 2);
        ty += 22;

        /* Pinky */
        gh.id = PINKY;
        gh.pos.x = (float)(SCREEN_W/2 - 60); gh.pos.y = (float)(ty + 6);
        draw_ghost(ren, &gh, 0);
        draw_text_s(ren, "-SPEEDY-  PINKY",  SCREEN_W/2 - 36, ty, pink_c, 2);
        ty += 22;

        /* Inky */
        gh.id = INKY;
        gh.pos.x = (float)(SCREEN_W/2 - 60); gh.pos.y = (float)(ty + 6);
        draw_ghost(ren, &gh, 0);
        draw_text_s(ren, "-BASHFUL- INKY",   SCREEN_W/2 - 36, ty, cyan, 2);
        ty += 22;

        /* Clyde */
        gh.id = CLYDE;
        gh.pos.x = (float)(SCREEN_W/2 - 60); gh.pos.y = (float)(ty + 6);
        draw_ghost(ren, &gh, 0);
        draw_text_s(ren, "-POKEY-   CLYDE",  SCREEN_W/2 - 36, ty, orange_c, 2);
        ty += 22;

        /* Points */
        ty += 6;
        fill_rect(ren, SCREEN_W/2 - 60, ty + 4, 4, 4, pink_c);
        draw_text_s(ren, "10  PTS", SCREEN_W/2 - 48, ty, white, 2);
        ty += 16;
        fill_rect(ren, SCREEN_W/2 - 62, ty + 2, 8, 8, pink_c);
        draw_text_s(ren, "50  PTS", SCREEN_W/2 - 48, ty, white, 2);
    }

    /* ---- Animation Pac-Man + fantômes traversant le bas ---- */
    {
        int ay = SCREEN_H - 80;
        float ax = g->attract_x;

        /* Fantômes derrière Pac-Man (décalés) */
        Ghost gh2;
        gh2.mode = GHOST_SCATTER; gh2.dir = DIR_LEFT;
        gh2.anim_frame = ((int)(ax / 8)) % 2;
        gh2.score_shown = 0; gh2.score_timer = 0;
        int ghost_ids[4] = { BLINKY, PINKY, INKY, CLYDE };
        for (int i = 0; i < 4; i++) {
            gh2.id = (GhostId)ghost_ids[i];
            gh2.pos.x = ax + 20 + i * 22;
            gh2.pos.y = (float)ay;
            draw_ghost(ren, &gh2, 0);
        }

        /* Pac-Man devant */
        Pacman pac2;
        pac2.pos.x = ax; pac2.pos.y = (float)ay;
        pac2.dir = DIR_LEFT;
        pac2.anim_frame = ((int)(ax / 6)) % 4;
        pac2.dead = 0; pac2.dead_frame = 0;
        draw_pacman(ren, &pac2);
    }

    /* ---- "PRESS ENTER TO PLAY" clignotant ---- */
    {
        Uint32 t = SDL_GetTicks();
        if ((t / 500) % 2 == 0) {
            int tw = 16 * 6 * 2;
            draw_text_s(ren, "PRESS ENTER TO PLAY",
                        SCREEN_W/2 - tw/2, SCREEN_H - 50, yellow, 2);
        }
    }

    /* Copyright */
    draw_text_s(ren, "(C) 1980 NAMCO LTD.", SCREEN_W/2 - 19*6, SCREEN_H - 30, grey, 2);
}

void sprites_init(SDL_Renderer *ren) { (void)ren; }
void sprites_free(void) {}
