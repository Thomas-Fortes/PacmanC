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
 * Vérifie si un personnage centré en (px,py) peut avancer dans la direction dir.
 *
 * On ne teste que les 2 coins AVANT dans la direction de mouvement (et non les
 * 4 coins) afin d'éviter qu'un mur perpendiculaire (derrière ou sur le côté)
 * bloque faussement le déplacement — c'est la cause principale du bug "coincé".
 *
 * forward : demi-longueur dans la direction de mouvement  (6 px)
 * side    : demi-largeur perpendiculaire                  (5 px)
 *           -> l'entité peut être à ±(8-5)=3 px du centre de sa voie
 */
int maze_can_move(Game *g, float px, float py, Direction dir, int is_ghost) {
    /*
     * forward > CELL_SIZE/2 est INDISPENSABLE : cela garantit que le point
     * testé est dans la cellule SUIVANTE et non dans la cellule courante.
     * Avec 0.45*16=7.2 < 8, on testait la cellule courante → fantômes
     * entraient dans les murs. Avec 0.56*16=9 > 8, on teste bien la suivante.
     *
     * side < CELL_SIZE/2 : tolérance latérale de 3 px dans les couloirs.
     */
    float forward = CELL_SIZE * 0.56f;  /* 9 px  — teste la cellule suivante */
    float side    = CELL_SIZE * 0.28f;  /* 4.5 px — tolérance latérale       */
    float p0x, p0y, p1x, p1y;

    switch (dir) {
        case DIR_RIGHT:
            p0x = px + forward; p0y = py - side;
            p1x = px + forward; p1y = py + side;
            break;
        case DIR_LEFT:
            p0x = px - forward; p0y = py - side;
            p1x = px - forward; p1y = py + side;
            break;
        case DIR_DOWN:
            p0x = px - side; p0y = py + forward;
            p1x = px + side; p1y = py + forward;
            break;
        case DIR_UP:
            p0x = px - side; p0y = py - forward;
            p1x = px + side; p1y = py - forward;
            break;
        default: return 1;
    }

    float pts[2][2] = { {p0x, p0y}, {p1x, p1y} };
    for (int i = 0; i < 2; i++) {
        float fx = pts[i][0];
        float fy = pts[i][1];
        if (fx < 0)                      fx += MAZE_COLS * CELL_SIZE;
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
