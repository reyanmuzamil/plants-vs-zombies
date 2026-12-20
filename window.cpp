#include <cstdio>
#include <iterator>
#include "gamengine.h"
#include "raylib.h"

namespace {
constexpr int boardLeft = 112;
constexpr int boardTop = 184;
constexpr int cellWidth = 90;
constexpr int cellHeight = 78;
constexpr double tickSeconds = 0.4;
constexpr Color background{22, 37, 31, 255};
constexpr Color lightTile{79, 117, 78, 255};
constexpr Color darkTile{70, 105, 71, 255};
constexpr Color ink{234, 239, 215, 255};
constexpr Color highlight{254, 218, 115, 255};
constexpr Rectangle undoButton{812, 18, 110, 38};

struct PlantCard {
    PlantType type;
    const char* name;
    Color color;
};

constexpr PlantCard cards[] = {
    {PLANT_SUNFLOWER, "Sunflower", GOLD},
    {PLANT_PEASHOOTER, "Peashooter", LIME},
    {PLANT_WALLNUT, "Wall-nut", BEIGE},
    {PLANT_SNOW_PEA, "Snow pea", SKYBLUE},
    {PLANT_REPEATER, "Repeater", GREEN},
    {PLANT_POTATO_MINE, "Potato mine", ORANGE},
    {PLANT_CHERRY_BOMB, "Cherry bomb", RED}
};

Rectangle cardBounds(int index) {
    return {38.0f + index * 127, 74, 122, 64};
}

Rectangle cellBounds(int row, int col) {
    return {static_cast<float>(boardLeft + col * cellWidth),
            static_cast<float>(boardTop + row * cellHeight), cellWidth, cellHeight};
}

void setupBoard(GameEngine& game) {
    game.placeplant(2, 1, PLANT_SUNFLOWER);
    game.placeplant(2, 2, PLANT_SNOW_PEA);
    game.placeplant(2, 5, PLANT_WALLNUT);
    game.moveStack.clear(); // Only player placements can be undone.
    game.spawnZombie(2, ZOMBIE_REGULAR);
    game.spawnZombie(2, ZOMBIE_SMART_SWITCHER);
}

void advanceGame(GameEngine& game, double& elapsed) {
    while (elapsed >= tickSeconds && game.status == STATUS_ACTIVE) {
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

void handleClick(GameEngine& game, PlantType& selected, Vector2 mouse) {
    if (game.status != STATUS_ACTIVE) return;
    if (CheckCollisionPointRec(mouse, undoButton)) {
        // A destroyed plant can leave an expired entry on the engine's stack.
        const int previousSun = game.sun;
        while (!game.moveStack.isEmpty() && game.sun == previousSun) {
            game.undoLastMove();
        }
        return;
    }
    for (int i = 0; i < std::size(cards); ++i) {
        if (CheckCollisionPointRec(mouse, cardBounds(i))) {
            selected = selected == cards[i].type ? PLANT_NONE : cards[i].type;
            return;
        }
    }
    if (selected == PLANT_NONE) return;
    for (int row = 0; row < GRID_ROWS; ++row) {
        for (int col = 0; col < GRID_COLS; ++col) {
            if (CheckCollisionPointRec(mouse, cellBounds(row, col))) {
                game.placeplant(row, col, selected);
                return;
            }
        }
    }
}

void drawControls(const GameEngine& game, PlantType selected, Vector2 mouse) {
    DrawText("Lane Defense", 38, 22, 30, ink);
    DrawText(TextFormat("Sun %d", game.sun), 312, 26, 22, highlight);
    DrawText(TextFormat("Brains %d", game.brains), 496, 26, 22, ink);
    const bool canUndo = !game.moveStack.isEmpty() && game.status == STATUS_ACTIVE;
    DrawRectangleRec(undoButton, canUndo ? lightTile : Color{43, 58, 49, 255});
    DrawText("Undo", 842, 27, 20, canUndo ? ink : GRAY);
    for (int i = 0; i < std::size(cards); ++i) {
        const PlantCard& card = cards[i];
        const Rectangle bounds = cardBounds(i);
        const int cost = getPlantCost(card.type);
        const int x = static_cast<int>(bounds.x);
        DrawRectangleRec(bounds, CheckCollisionPointRec(mouse, bounds) ? darkTile : Color{39, 62, 50, 255});
        if (selected == card.type) DrawRectangleLinesEx(bounds, 3, highlight);
        DrawText(card.name, x + 10, 84, 16, ink);
        DrawCircle(x + 17, 118, 6, card.color);
        DrawText(TextFormat("%d sun", cost), x + 32, 110, 16, game.sun >= cost ? highlight : PINK);
    }
}

void drawPlant(int type, int x, int y) {
    for (const auto& card : cards) {
        if (card.type != type) continue;
        DrawCircle(x, y - 8, 13, background);
        DrawCircle(x, y - 8, 10, card.color);
        DrawText(card.name, x - MeasureText(card.name, 14) / 2, y + 4, 14, WHITE);
        return;
    }
}

void drawBoard(const GameEngine& game, Vector2 mouse, PlantType selected) {
    ClearBackground(background);
    drawControls(game, selected, mouse);
    const char* hint = selected == PLANT_NONE ? "Select a plant" : "Click an empty cell";
    if (game.sun < getPlantCost(selected)) hint = "Not enough sun";
    char hoverLabel[40] = "";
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
                if (selected != PLANT_NONE && type != PLANT_NONE) hint = "Cell occupied";
                DrawRectangleLinesEx(cell, 3, highlight);
                std::snprintf(hoverLabel, sizeof(hoverLabel), "Row %d   Col %d", row, col);
            }
        }
        drawLane(game, row, centerY);
    }
    DrawText(TextFormat("Tick %d", game.tick_count), 38, 588, 18, ink);
    DrawText(hoverLabel, 176, 588, 18, ink);
    DrawText(game.status == STATUS_ZOMBIES_WIN ? "Zombies win" : hint, 370, 588, 18, highlight);
    DrawText("Z  Regular", 608, 588, 18, ORANGE);
    DrawText("S  Smart switcher", 744, 588, 18, PURPLE);
}
}

int main() {
    InitWindow(960, 620, "Lane Defense");
    if (!IsWindowReady()) return 1;

    GameEngine game(1, 600, 600);
    setupBoard(game);
    SetTargetFPS(60);
    double elapsed = 0.0;
    PlantType selected = PLANT_NONE;
    while (!WindowShouldClose()) {
        elapsed += GetFrameTime();
        advanceGame(game, elapsed);
        const Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) handleClick(game, selected, mouse);
        BeginDrawing();
        drawBoard(game, mouse, selected);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
