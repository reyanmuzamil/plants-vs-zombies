#include <cstdio>
#include "gamengine.h"
#include "raylib.h"

namespace {
constexpr int boardLeft = 112;
constexpr int boardTop = 104;
constexpr int cellWidth = 90;
constexpr int cellHeight = 78;
constexpr double tickSeconds = 0.4;
constexpr Color background{22, 37, 31, 255};
constexpr Color lightTile{79, 117, 78, 255};
constexpr Color darkTile{70, 105, 71, 255};
constexpr Color ink{234, 239, 215, 255};
constexpr Color highlight{254, 218, 115, 255};

Rectangle cellBounds(int row, int col) {
    return {static_cast<float>(boardLeft + col * cellWidth),
            static_cast<float>(boardTop + row * cellHeight), cellWidth, cellHeight};
}

void setupBoard(GameEngine& game) {
    game.placeplant(2, 1, PLANT_SUNFLOWER);
    game.placeplant(2, 2, PLANT_SNOW_PEA);
    game.placeplant(2, 5, PLANT_WALLNUT);
    game.spawnZombie(2, ZOMBIE_REGULAR);
    game.spawnZombie(2, ZOMBIE_SMART_SWITCHER);
}

void advanceGame(GameEngine& game, double& elapsed) {
    while (elapsed >= tickSeconds && game.status == STATUS_ACTIVE) {
        // The console demo plants the bomb immediately before tick 12.
        if (game.tick_count == 11) {
            game.placeplant(2, 6, PLANT_CHERRY_BOMB);
        }
        game.tick();
        elapsed -= tickSeconds;
    }
}

void drawLane(const GameEngine& game, int row, int centerY) {
    for (auto* node = game.zombieLanes[row].getHead(); node; node = node->next) {
        const Zombie& zombie = node->data;
        const float x = boardLeft + zombie.x * cellWidth;
        // Both zombies spawn at the same x. Offset their markers within the lane.
        const bool switcher = zombie.type == ZOMBIE_SMART_SWITCHER;
        const float y = centerY + (switcher ? -27.0f : 28.0f);
        DrawCircleV({x, y}, 11, background);
        DrawCircleV({x, y}, 9, switcher ? PURPLE : ORANGE);
        DrawText(switcher ? "S" : "Z", static_cast<int>(x) - 4, static_cast<int>(y) - 5, 10, background);
    }

    for (auto* node = game.peaLanes[row].getHead(); node; node = node->next) {
        const Projectile& pea = node->data;
        const Vector2 position{boardLeft + pea.x * cellWidth, centerY + 1.0f};
        DrawCircleV(position, 7, background);
        DrawCircleV(position, 5, pea.type == PROJ_FROZEN_PEA ? SKYBLUE : LIME);
    }
}

void drawPlant(int type, int x, int y) {
    const char* name = "Plant";
    Color color = ink;
    switch (type) {
        case PLANT_SUNFLOWER: name = "Sunflower"; color = GOLD; break;
        case PLANT_SNOW_PEA: name = "Snow pea"; color = SKYBLUE; break;
        case PLANT_WALLNUT: name = "Wall-nut"; color = BEIGE; break;
        case PLANT_CHERRY_BOMB: name = "Cherry bomb"; color = RED; break;
    }
    DrawCircle(x, y - 8, 13, background);
    DrawCircle(x, y - 8, 10, color);
    DrawText(name, x - MeasureText(name, 14) / 2, y + 4, 14, WHITE);
}

void drawBoard(const GameEngine& game, Vector2 mouse) {
    ClearBackground(background);
    DrawText("Lane Defense", 34, 26, 32, ink);
    char hoverLabel[40] = "Hover over a cell";
    for (int row = 0; row < GRID_ROWS; ++row) {
        const int centerY = boardTop + row * cellHeight + cellHeight / 2;
        DrawText(TextFormat("%d", row), 22, centerY - 9, 18, ink);
        if (game.has_lawnmower[row]) {
            DrawRectangle(54, centerY - 7, 28, 13, ORANGE);
            DrawCircle(60, centerY + 7, 4, GRAY);
            DrawCircle(77, centerY + 7, 4, GRAY);
        }
        for (int col = 0; col < GRID_COLS; ++col) {
            const Rectangle cell = cellBounds(row, col);
            const int centerX = static_cast<int>(cell.x) + cellWidth / 2;
            if (row == 0) {
                DrawText(TextFormat("%d", col), centerX - 5, boardTop - 26, 18, ink);
            }
            DrawRectangleRec(cell, (row + col) % 2 == 0 ? lightTile : darkTile);
            const int type = game.grid[row][col].plant_type;
            if (type != PLANT_NONE) drawPlant(type, centerX, centerY);
            if (CheckCollisionPointRec(mouse, cell)) {
                DrawRectangleLinesEx(cell, 3, highlight);
                std::snprintf(hoverLabel, sizeof(hoverLabel), "Row %d   Col %d", row, col);
            }
        }
        drawLane(game, row, centerY);
    }
    DrawText(hoverLabel, 922 - MeasureText(hoverLabel, 20), 35, 20, ink);
    DrawText(TextFormat("Tick %d", game.tick_count), boardLeft, 508, 18, ink);
    DrawText("Z  Regular", 608, 508, 18, ORANGE);
    DrawText("S  Smart switcher", 744, 508, 18, PURPLE);
}
}

int main() {
    InitWindow(960, 540, "Lane Defense");
    if (!IsWindowReady()) return 1;

    GameEngine game(1, 600, 600);
    setupBoard(game);
    SetTargetFPS(60);
    double elapsed = 0.0;
    while (!WindowShouldClose()) {
        elapsed += GetFrameTime();
        advanceGame(game, elapsed);
        BeginDrawing();
        drawBoard(game, GetMousePosition());
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
