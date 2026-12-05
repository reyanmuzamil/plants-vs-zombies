#include <iostream>
#include "gamengine.h"

int main() {
    GameEngine game(1, 600, 600);

    // 1. Place plants & test Undo Stack
    game.placeplant(2, 1, PLANT_SUNFLOWER);
    game.placeplant(2, 2, PLANT_SNOW_PEA);
    game.placeplant(2, 5, PLANT_WALLNUT);

    game.placeplant(0, 0, PLANT_REPEATER);
    std::cout << "Sun before undo: " << game.sun << "\n";
    game.undoLastMove();
    std::cout << "Sun after undo:  " << game.sun << "\n";

    // 2. Spawn zombies in Lane 2 (Regular + Smart BFS Switcher)
    game.spawnZombie(2, ZOMBIE_REGULAR);
    game.spawnZombie(2, ZOMBIE_SMART_SWITCHER);

    // 3. Run 16 ticks and print the lawn
    for (int t = 1; t <= 16; t++) {
        if (t == 12) {
            std::cout << "\n--- Planting Cherry Bomb at (2, 6) ---\n";
            game.placeplant(2, 6, PLANT_CHERRY_BOMB);
        }
        game.tick();
        game.printGrid();
    }

    return 0;
}