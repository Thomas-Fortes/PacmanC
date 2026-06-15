# Pac-Man en C

Implémentation du jeu Pac-Man en C, réalisée dans le cadre d'un projet d'algorithmique au CNAM.

## Structure du projet

```
pacmanC/
├── src/
│   ├── main.c       # Point d'entrée, boucle principale
│   ├── main.h       # Définitions, constantes et structures globales
│   ├── game.c       # Logique de jeu (score, états, boucle de jeu)
│   ├── pacman.c     # Déplacements et comportement de Pac-Man
│   ├── ghost.c      # IA et comportement des fantômes
│   ├── maze.c       # Gestion du labyrinthe et des collisions
│   └── sprites.c    # Affichage des sprites et rendu graphique
├── Makefile
└── README.md
```

## Compilation

```bash
make
```

## Lancement

```bash
./pacman
```

## Nettoyage

```bash
make clean
```

## Fonctionnalités

- Déplacement de Pac-Man dans le labyrinthe
- Comportement des fantômes (IA)
- Gestion des points et du score
- Collisions avec les murs et les fantômes
- Affichage graphique via sprites
