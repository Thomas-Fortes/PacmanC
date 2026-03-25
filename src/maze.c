/*
 * maze.c — Labyrinthe Pac-Man (fidèle à l'original Namco 1980)
 */
#include "main.h"

/*
 * Labyrinthe original 28x31.
 * 0=vide, 1=mur, 2=point, 3=energizer, 4=porte ghost-house, 5=tunnel
 *
 * Le labyrinthe est encodé ligne par ligne depuis le haut.
 * Les tunnels (lignes 14) permettent le wrap-around.
 */
static const int INITIAL_MAZE[MAZE_ROWS][MAZE_COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,2,1,1,1,1,1,2,1,1,2,1,1,1,1,1,2,1,1,1,1,2,1},
    {1,3,1,1,1,1,2,1,1,1,1,1,2,1,1,2,1,1,1,1,1,2,1,1,1,1,3,1},
    {1,2,1,1,1,1,2,1,1,1,1,1,2,1,1,2,1,1,1,1,1,2,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,2,1},
    {1,2,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,1,1,2,2,2,2,1,1,2,2,2,2,1,1,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,2,1,1,1,1,1,0,1,1,0,1,1,1,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,1,1,1,0,1,1,0,1,1,1,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,0,0,0,0,0,0,0,0,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,1,1,1,4,4,1,1,1,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,1,0,0,0,0,0,0,1,0,1,1,2,1,1,1,1,1,1},
    {5,0,0,0,0,0,2,0,0,0,1,0,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0,5},
    {1,1,1,1,1,1,2,1,1,0,1,0,0,0,0,0,0,1,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,1,1,1,1,1,1,1,1,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,0,0,0,0,0,0,0,0,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,1,1,1,1,1,1,1,1,0,1,1,2,1,1,1,1,1,1},
    {1,1,1,1,1,1,2,1,1,0,1,1,1,1,1,1,1,1,0,1,1,2,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,2,1,1,1,1,1,2,1,1,2,1,1,1,1,1,2,1,1,1,1,2,1},
    {1,2,1,1,1,1,2,1,1,1,1,1,2,1,1,2,1,1,1,1,1,2,1,1,1,1,2,1},
    {1,3,2,2,1,1,2,2,2,2,2,2,2,0,0,2,2,2,2,2,2,2,1,1,2,2,3,1},
    {1,1,1,2,1,1,2,1,1,2,1,1,1,1,1,1,1,1,2,1,1,2,1,1,2,1,1,1},
    {1,1,1,2,1,1,2,1,1,2,1,1,1,1,1,1,1,1,2,1,1,2,1,1,2,1,1,1},
    {1,2,2,2,2,2,2,1,1,2,2,2,2,1,1,2,2,2,2,1,1,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,1,1,2,1},
    {1,2,1,1,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

void maze_init(Game *g) {
    int dots = 0;
    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {
            g->maze[r][c] = INITIAL_MAZE[r][c];
            g->initial_maze[r][c] = INITIAL_MAZE[r][c];
            if (INITIAL_MAZE[r][c] == CELL_DOT || INITIAL_MAZE[r][c] == CELL_ENERGIZER)
                dots++;
        }
    }
    g->total_dots = dots;
}

Cell pos_to_cell(float px, float py) {
    Cell c;
    c.x = (int)(px / CELL_SIZE);
    c.y = (int)(py / CELL_SIZE);
    if (c.x < 0) c.x = 0;
    if (c.x >= MAZE_COLS) c.x = MAZE_COLS - 1;
    if (c.y < 0) c.y = 0;
    if (c.y >= MAZE_ROWS) c.y = MAZE_ROWS - 1;
    return c;
}

Pos cell_to_pos(int col, int row) {
    Pos p;
    p.x = col * CELL_SIZE + CELL_SIZE / 2.0f;
    p.y = row * CELL_SIZE + CELL_SIZE / 2.0f;
    return p;
}

int maze_is_wall(Game *g, int col, int row) {
    if (col < 0 || col >= MAZE_COLS || row < 0 || row >= MAZE_ROWS)
        return 1;
    return g->maze[row][col] == CELL_WALL;
}

int maze_is_ghost_door(Game *g, int col, int row) {
    if (col < 0 || col >= MAZE_COLS || row < 0 || row >= MAZE_ROWS)
        return 0;
    return g->maze[row][col] == CELL_GHOST_DOOR;
}

/*
 * Vérifie si un personnage centré en (px,py) peut avancer d'un pas
 * dans la direction dir.
 * is_ghost : les fantômes peuvent passer la porte, Pac-Man non.
 *            En mode EATEN les fantômes traversent aussi la porte.
 * Retourne 1 si le mouvement est libre.
 */
int maze_can_move(Game *g, float px, float py, Direction dir, int is_ghost) {
    float nx = px, ny = py;
    float margin = CELL_SIZE * 0.45f; /* demi-largeur de collision           */

    switch (dir) {
        case DIR_RIGHT: nx += 1; break;
        case DIR_LEFT:  nx -= 1; break;
        case DIR_DOWN:  ny += 1; break;
        case DIR_UP:    ny -= 1; break;
        default: return 1;
    }

    /* Tunnels wrap-around */
    if (nx < 0)                  nx += MAZE_COLS * CELL_SIZE;
    if (nx >= MAZE_COLS * CELL_SIZE) nx -= MAZE_COLS * CELL_SIZE;

    /* Vérification des 4 coins du sprite */
    float points[4][2] = {
        { nx - margin + 1, ny - margin + 1 },
        { nx + margin - 1, ny - margin + 1 },
        { nx - margin + 1, ny + margin - 1 },
        { nx + margin - 1, ny + margin - 1 },
    };

    for (int i = 0; i < 4; i++) {
        float fx = points[i][0];
        float fy = points[i][1];
        if (fx < 0) fx += MAZE_COLS * CELL_SIZE;
        if (fx >= MAZE_COLS * CELL_SIZE) fx -= MAZE_COLS * CELL_SIZE;
        int col = (int)(fx / CELL_SIZE);
        int row = (int)(fy / CELL_SIZE);
        if (col < 0 || col >= MAZE_COLS || row < 0 || row >= MAZE_ROWS)
            continue;
        int cell = g->maze[row][col];
        if (cell == CELL_WALL)
            return 0;
        if (!is_ghost && cell == CELL_GHOST_DOOR)
            return 0;
    }
    return 1;
}

void maze_eat_dot(Game *g, int col, int row) {
    if (col < 0 || col >= MAZE_COLS || row < 0 || row >= MAZE_ROWS) return;
    int cell = g->maze[row][col];
    if (cell == CELL_DOT) {
        g->maze[row][col] = CELL_EMPTY;
        g->score += 10;
        g->dots_eaten++;
        g->global_dot_counter++;
    } else if (cell == CELL_ENERGIZER) {
        g->maze[row][col] = CELL_EMPTY;
        g->score += 50;
        g->dots_eaten++;
        g->global_dot_counter++;
    }
}

int maze_count_dots(Game *g) {
    int n = 0;
    for (int r = 0; r < MAZE_ROWS; r++)
        for (int c = 0; c < MAZE_COLS; c++)
            if (g->maze[r][c] == CELL_DOT || g->maze[r][c] == CELL_ENERGIZER)
                n++;
    return n;
}
