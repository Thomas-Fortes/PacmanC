/*
 * Pac-Man - CNAM Projet de Structure de données et Algorithmes
 * Remake fidèle du Pac-Man Namco (1980)
 * SDL2 - Affichage par sprites uniquement
 */
#ifndef MAIN_H
#define MAIN_H

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- Dimensions fenêtre ---- */
#define WINDOW_TITLE   "Pac-Man"
#define CELL_SIZE      16          /* pixels par cellule de labyrinthe          */
#define MAZE_COLS      28
#define MAZE_ROWS      31
#define SCREEN_W       (MAZE_COLS * CELL_SIZE)           /* 448 */
#define SCREEN_H       (MAZE_ROWS * CELL_SIZE + 48)      /* 544 (+ HUD) */
#define HUD_HEIGHT     48

/* ---- Tick & vitesses (ms) ---- */
#define FRAME_MS       16          /* ~62 fps                                   */
#define PACMAN_SPEED   8           /* cellules / seconde (vitesse de base)      */
#define GHOST_SPEED    7
#define GHOST_FRIGHT_SPEED 4
#define FRIGHTENED_DURATION 6000  /* ms                                        */
#define GHOST_EATEN_DURATION 600  /* ms clignotement yeux                      */

/* ---- Tailles sprites ---- */
#define SPRITE_W  16
#define SPRITE_H  16

/* ---- Couleurs (palette approximative arcade) ---- */
#define COL_BLACK   {   0,   0,   0, 255 }
#define COL_YELLOW  { 255, 255,   0, 255 }
#define COL_WHITE   { 255, 255, 255, 255 }
#define COL_BLUE    {  33,  33, 255, 255 }
#define COL_CYAN    {   0, 255, 255, 255 }
#define COL_PINK    { 255, 184, 255, 255 }
#define COL_ORANGE  { 255, 184,  82, 255 }
#define COL_RED     { 255,   0,   0, 255 }
#define COL_WALL    {  33,  33, 255, 255 }
#define COL_DOT     { 255, 184, 255, 255 }

/* ---- Directions ---- */
typedef enum { DIR_NONE=-1, DIR_RIGHT=0, DIR_DOWN=1, DIR_LEFT=2, DIR_UP=3 } Direction;

/* ---- Cellules labyrinthe ---- */
typedef enum {
    CELL_EMPTY   = 0,
    CELL_WALL    = 1,
    CELL_DOT     = 2,
    CELL_ENERGIZER = 3,
    CELL_GHOST_DOOR= 4,   /* porte de la ghost-house                           */
    CELL_TUNNEL  = 5,
} CellType;

/* ---- Etat du jeu ---- */
typedef enum {
    GS_ATTRACT,          /* écran titre                                       */
    GS_READY,
    GS_PLAYING,
    GS_DYING,
    GS_LEVEL_COMPLETE,
    GS_GAME_OVER,
} GameState;

#define SCORE_HISTORY_SIZE 5

/* ---- Etat fantôme ---- */
typedef enum {
    GHOST_SCATTER,
    GHOST_CHASE,
    GHOST_FRIGHTENED,
    GHOST_EATEN,
    GHOST_HOUSE,       /* retour ou attente dans la maison                     */
    GHOST_LEAVING,     /* sortie de la maison                                  */
} GhostMode;

/* ---- Index fantômes ---- */
typedef enum {
    BLINKY = 0,
    PINKY  = 1,
    INKY   = 2,
    CLYDE  = 3,
} GhostId;

/* ---- Position flottante (pixels) ---- */
typedef struct { float x, y; } Pos;
typedef struct { int x, y; }   Cell;

/* ---- Pac-Man ---- */
typedef struct {
    Pos   pos;          /* centre, pixels                                      */
    Direction dir;
    Direction next_dir;
    float speed;        /* px / ms                                             */
    int   anim_frame;   /* 0-3                                                 */
    Uint32 anim_timer;
    int   lives;
    int   dead;         /* animation de mort en cours                          */
    int   dead_frame;
    Uint32 dead_timer;
} Pacman;

/* ---- Fantôme ---- */
typedef struct {
    GhostId   id;
    Pos       pos;
    Direction dir;
    GhostMode mode;
    GhostMode prev_mode;  /* pour retour depuis frightened                    */
    float     speed;
    Cell      target;
    int       anim_frame;
    Uint32    anim_timer;
    Uint32    mode_timer;
    int       in_house;
    int       dot_counter; /* pour la logique de release                      */
    Uint32    flash_timer;
    int       flash_on;
    int       score_shown; /* points affichés après mangé                     */
    Uint32    score_timer;
} Ghost;

/* ---- Fruit ---- */
typedef struct {
    int    active;
    Cell   cell;
    int    type;       /* 0=cherry,1=strawberry,...                           */
    Uint32 timer;
    int    score_shown;
    Uint32 score_timer;
} Fruit;

/* ---- Jeu global ---- */
typedef struct {
    int       maze[MAZE_ROWS][MAZE_COLS];
    int       initial_maze[MAZE_ROWS][MAZE_COLS];
    Pacman    pac;
    Ghost     ghosts[4];
    Fruit     fruit;
    int       score;
    int       high_score;
    int       score_history[SCORE_HISTORY_SIZE];
    int       level;
    int       dots_eaten;
    int       total_dots;
    GameState state;
    Uint32    state_timer;
    Uint32    global_dot_counter;
    int       use_global_dot_counter;
    int       ghost_eaten_combo;  /* 1,2,4,8 x 200                           */
    int       energizer_active;
    Uint32    energizer_timer;
    /* scatter/chase alternance */
    int       scatter_chase_phase;
    Uint32    scatter_chase_timer;
    int       ready_shown;
    Uint32    ready_timer;
    /* animation écran titre */
    float     attract_x;
    int       attract_dir;
    Uint32    attract_timer;
} Game;

/* ---- Prototypes ---- */
/* sprites.c */
void sprites_init(SDL_Renderer *ren);
void sprites_free(void);
void draw_maze(SDL_Renderer *ren, Game *g);
void draw_pacman(SDL_Renderer *ren, Pacman *p);
void draw_ghost(SDL_Renderer *ren, Ghost *gh, int frightened_flash);
void draw_fruit(SDL_Renderer *ren, Fruit *f);
void draw_hud(SDL_Renderer *ren, Game *g);
void draw_text(SDL_Renderer *ren, const char *txt, int x, int y, SDL_Color col);
void draw_text_s(SDL_Renderer *ren, const char *txt, int x, int y, SDL_Color col, int scale);
void draw_score_popup(SDL_Renderer *ren, int score, int x, int y);
void draw_lives(SDL_Renderer *ren, int lives, int x, int y);
void draw_ready(SDL_Renderer *ren);
void draw_game_over(SDL_Renderer *ren);
void draw_attract(SDL_Renderer *ren, Game *g);

/* maze.c */
void maze_init(Game *g);
int  maze_can_move(Game *g, float px, float py, Direction dir, int is_ghost);
Cell pos_to_cell(float px, float py);
Pos  cell_to_pos(int col, int row);
int  maze_is_wall(Game *g, int col, int row);
int  maze_is_ghost_door(Game *g, int col, int row);
void maze_eat_dot(Game *g, int col, int row);
int  maze_count_dots(Game *g);

/* pacman.c */
void pacman_init(Pacman *p);
void pacman_update(Game *g, Uint32 dt);
void pacman_die(Pacman *p);

/* ghost.c */
void ghosts_init(Game *g);
void ghosts_update(Game *g, Uint32 dt);
void ghost_set_frightened(Game *g);
void ghost_eaten(Game *g, int idx);
Cell ghost_scatter_target(GhostId id);

/* game.c */
void game_init(Game *g);
void game_start(Game *g);
void game_update(Game *g, Uint32 dt);
void game_new_level(Game *g);
void game_reset_positions(Game *g);

#endif /* MAIN_H */
