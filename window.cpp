#include <cstdio>
#include <iterator>
#include <optional>
#include "gamengine.h"
#include "graphics.h"

namespace {
constexpr int boardLeft = 150;
constexpr int boardTop = 175;
constexpr int cellWidth = 80;
constexpr int cellHeight = 90;
constexpr double tickSeconds = 0.4;
constexpr Color background{22, 37, 31, 255};
constexpr Color ink{234, 239, 215, 255};
constexpr Color highlight{254, 218, 115, 255};
constexpr Rectangle undoButton{793, 28, 91, 48};

struct PlantCard {
    PlantType type;
    const char* name;
};

constexpr PlantCard cards[] = {
    {PLANT_SUNFLOWER, "Sunflower"},
    {PLANT_PEASHOOTER, "Peashooter"},
    {PLANT_WALLNUT, "Wall-nut"},
    {PLANT_SNOW_PEA, "Snow pea"},
    {PLANT_REPEATER, "Repeater"},
    {PLANT_POTATO_MINE, "Potato mine"},
    {PLANT_CHERRY_BOMB, "Cherry bomb"}
};

Rectangle cardBounds(int index) {
    return {190.0f + index * 86, 8, 64, 89};
}

Rectangle cellBounds(int row, int col) {
    return {static_cast<float>(boardLeft + col * cellWidth),
            static_cast<float>(boardTop + row * cellHeight), cellWidth, cellHeight};
}

struct Spawn {
    int tick;
    int lane;
    ZombieType type;
};

constexpr Spawn schedule[] = {
    {0, 2, ZOMBIE_REGULAR}, {8, 0, ZOMBIE_REGULAR}, {16, 4, ZOMBIE_REGULAR},
    {50, 1, ZOMBIE_CONEHEAD}, {55, 3, ZOMBIE_CONEHEAD}, {60, 2, ZOMBIE_SMART_SWITCHER},
    {65, 0, ZOMBIE_REGULAR}, {70, 4, ZOMBIE_REGULAR},
    {100, 2, ZOMBIE_BUCKETHEAD}, {105, 4, ZOMBIE_NEWSPAPER}, {110, 0, ZOMBIE_NEWSPAPER},
    {115, 3, ZOMBIE_CONEHEAD}, {120, 1, ZOMBIE_BUCKETHEAD},
    {125, 2, ZOMBIE_SMART_SWITCHER}, {130, 4, ZOMBIE_REGULAR}
};

struct Match {
    GameEngine game{1, 600, 700};
    PlantType selected = PLANT_NONE;
    double elapsed = 0;
    size_t nextSpawn = 0;

    Match() {
        game.placeplant(2, 1, PLANT_SUNFLOWER);
        game.placeplant(2, 2, PLANT_SNOW_PEA);
        game.placeplant(2, 5, PLANT_WALLNUT);
        game.moveStack.clear();
        spawnDue();
    }

    void spawnDue() {
        while (nextSpawn < std::size(schedule) && schedule[nextSpawn].tick <= game.tick_count) {
            const Spawn& spawn = schedule[nextSpawn];
            if (game.brains < getZombieCost(spawn.type)) return;
            game.spawnZombie(spawn.lane, spawn.type);
            ++nextSpawn;
        }
    }

    bool cleared() const {
        if (nextSpawn < std::size(schedule)) return false;
        for (const auto& lane : game.zombieLanes) {
            if (!lane.isEmpty()) return false;
        }
        return true;
    }

    void advance(double seconds) {
        if (game.status != STATUS_ACTIVE) return;
        elapsed += seconds;
        while (elapsed >= tickSeconds) {
            elapsed -= tickSeconds;
            game.tick();
            if (game.status != STATUS_ACTIVE) break;
            spawnDue();
            if (cleared()) {
                game.status = STATUS_PLANTS_WIN;
                break;
            }
        }
        if (game.status != STATUS_ACTIVE) elapsed = 0;
    }
};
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

void drawSprite(Texture2D texture, float x, float y, float scale = 1, Color tint = WHITE) {
    Vector2 origin{x - texture.width * scale / 2, y - texture.height * scale / 2};
    DrawTextureEx(texture, origin, 0, scale, tint);
}

void drawControls(const Graphics& art, const GameEngine& game, PlantType selected, Vector2 mouse, int frame) {
    drawSprite(art.sun[frame % art.sun.size()], 44, 33, 0.8f);
    DrawText(TextFormat("%d", game.sun), 80, 21, 26, highlight);
    DrawText(TextFormat("Brains  %d", game.brains), 24, 68, 20, ink);
    const bool canUndo = !game.moveStack.isEmpty() && game.status == STATUS_ACTIVE;
    const bool hover = canUndo && CheckCollisionPointRec(mouse, undoButton);
    DrawRectangleRounded(undoButton, 0.3f, 8, hover ? highlight : Color{55, 83, 64, 255});
    DrawText("Undo", 809, 41, 22, hover ? background : (canUndo ? ink : GRAY));
    for (int i = 0; i < std::size(cards); ++i) {
        const auto type = cards[i].type;
        const Rectangle bounds = cardBounds(i);
        const bool affordable = game.sun >= getPlantCost(type);
        DrawTextureV(art.cards[type], {bounds.x, bounds.y}, affordable ? WHITE : GRAY);
        if (selected == type || CheckCollisionPointRec(mouse, bounds)) {
            Rectangle border{bounds.x - 4, bounds.y - 4, bounds.width + 8, bounds.height + 8};
            DrawRectangleLinesEx(border, 3, selected == type ? highlight : WHITE);
        }
    }
}

Texture2D plantFrame(const Graphics& art, const Tile& tile, int frame) {
    if (tile.plant_type == PLANT_POTATO_MINE && tile.cooldown > 0) return art.buriedMine;
    const Animation* frames = &art.plants[tile.plant_type];
    if (tile.plant_type == PLANT_WALLNUT) {
        if (tile.hp <= 333) frames = &art.broken;
        else if (tile.hp <= 666) frames = &art.cracked;
    }
    return (*frames)[frame % frames->size()];
}

void drawLane(const Graphics& art, const GameEngine& game, int row, float centerY, int frame) {
    for (auto* node = game.zombieLanes[row].getHead(); node; node = node->next) {
        const Zombie& z = node->data;
        const auto& sprites = art.zombie(z);
        const int col = static_cast<int>(std::floor(z.x));
        const bool biting = col >= 0 && col < GRID_COLS && game.grid[row][col].plant_type != PLANT_NONE;
        const Animation& frames = biting ? sprites.attack : sprites.walk;
        const bool frozen = z.slow_ticks > 0;
        const Texture2D sprite = frames[((frozen ? frame / 2 : frame) + z.id) % frames.size()];
        // Zombie frames have transparent padding on the left. Anchor the feet to the lane.
        const bool switcher = z.type == ZOMBIE_SMART_SWITCHER;
        const float x = boardLeft + z.x * cellWidth + (switcher ? -18 : 0);
        const float feet = centerY + (switcher ? 21 : 43);
        const float scale = z.type == ZOMBIE_GARGANTUAR ? 1.05f : 0.77f;
        DrawTextureEx(sprite, {x - sprite.width * scale * 0.65f, feet - sprite.height * scale},
                      0, scale, frozen ? SKYBLUE : WHITE);
    }
    for (auto* node = game.peaLanes[row].getHead(); node; node = node->next) {
        const Projectile& pea = node->data;
        const Texture2D sprite = pea.type == PROJ_FROZEN_PEA ? art.icePea : art.pea;
        drawSprite(sprite, boardLeft + pea.x * cellWidth - 13, centerY - 12);
    }
}

void drawBoard(const Graphics& art, const GameEngine& game, Vector2 mouse, PlantType selected,
               int frame, double elapsed) {
    ClearBackground(background);
    // The lawn in Background_0 starts near (260, 80) and spans 720 x 500 pixels.
    DrawTexturePro(art.lawn, {110, 0, 1000, 600}, {0, 103, 1000, 540}, {}, 0, WHITE);
    drawControls(art, game, selected, mouse, frame);
    const char* hint = "Select a plant";
    for (const auto& card : cards) {
        if (selected == card.type) hint = card.name;
    }
    if (game.sun < getPlantCost(selected)) hint = "Not enough sun";
    for (int i = 0; i < std::size(cards); ++i) {
        if (CheckCollisionPointRec(mouse, cardBounds(i))) hint = cards[i].name;
    }
    char hoverLabel[40] = "";
    for (int row = 0; row < GRID_ROWS; ++row) {
        const float centerY = boardTop + row * cellHeight + cellHeight / 2;
        if (game.has_lawnmower[row]) drawSprite(art.mower, boardLeft - 35, centerY + 10, 0.9f);
        for (int col = 0; col < GRID_COLS; ++col) {
            const Rectangle cell = cellBounds(row, col);
            const Tile& tile = game.grid[row][col];
            const float x = cell.x + cell.width / 2;
            if (CheckCollisionPointRec(mouse, cell)) {
                const bool occupied = tile.plant_type != PLANT_NONE;
                const bool valid = !occupied && game.sun >= getPlantCost(selected);
                if (selected != PLANT_NONE && occupied) hint = "Cell occupied";
                DrawRectangleRec(cell, Fade(WHITE, 0.18f));
                DrawRectangleLinesEx(cell, 3, valid || selected == PLANT_NONE ? highlight : RED);
                if (selected != PLANT_NONE && valid) {
                    drawSprite(art.plants[selected].front(), x, centerY, 0.88f, Fade(WHITE, 0.55f));
                }
                std::snprintf(hoverLabel, sizeof(hoverLabel), "Row %d   Col %d", row, col);
            }
            if (tile.plant_type == PLANT_NONE) continue;
            DrawEllipse(static_cast<int>(x), static_cast<int>(centerY + 31), 28, 7, Fade(BLACK, 0.25f));
            int index = frame + row + col;
            if (tile.plant_type == PLANT_CHERRY_BOMB) {
                // Play the eight frames once over the two-tick fuse.
                index = (2 - tile.cooldown) * 4 + static_cast<int>(elapsed * 4 / tickSeconds);
            }
            drawSprite(plantFrame(art, tile, index), x, centerY, 0.88f);
        }
        drawLane(art, game, row, centerY, frame);
    }
    DrawText(game.status == STATUS_ZOMBIES_WIN ? "Zombies win" : hint, 25, 657, 20, highlight);
    DrawText(hoverLabel, 295, 657, 18, ink);
    DrawText("Flag = Smart switcher", 558, 657, 18, ink);
    const int wave = 1 + (game.tick_count >= 50) + (game.tick_count >= 100);
    DrawText(TextFormat("Wave %d / 3", wave), 844, 657, 18, highlight);
}

constexpr Rectangle startButton{593, 297, 236, 66};
constexpr Rectangle exitButton{613, 381, 196, 48};
constexpr Rectangle pauseButton{894, 28, 93, 48};
constexpr Rectangle resumeButton{360, 270, 280, 52};
constexpr Rectangle restartButton{360, 336, 280, 52};
constexpr Rectangle menuButton{360, 402, 280, 52};
constexpr Rectangle quitButton{360, 468, 280, 52};

void centered(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x - MeasureText(text, size) / 2, y, size, color);
}

void button(Rectangle bounds, const char* label, Vector2 mouse) {
    const bool hover = CheckCollisionPointRec(mouse, bounds);
    DrawRectangleRounded(bounds, 0.3f, 8, hover ? highlight : Color{55, 83, 64, 255});
    centered(label, bounds.x + bounds.width / 2, bounds.y + bounds.height / 2 - 11,
             22, hover ? background : ink);
}

void drawMenu(const Graphics& art, Vector2 mouse) {
    DrawTexturePro(art.menu, {0, 0, 900, 600}, {0, 0, 1000, 690}, {}, 0, WHITE);
    centered("LANE", 714, 115, 54, ink);
    centered("DEFENSE", 714, 176, 52, highlight);
    centered("Survive three waves", 714, 248, 20, WHITE);
    DrawRectangleRounded(startButton, 0.3f, 8, CheckCollisionPointRec(mouse, startButton) ? GOLD : highlight);
    drawSprite(art.start, 711, 330);
    button(exitButton, "Exit", mouse);
}

void drawOverlay(int status, Vector2 mouse) {
    DrawRectangle(0, 0, 1000, 690, Fade(BLACK, 0.55f));
    DrawRectangleRounded({282, 139, 436, 411}, 0.1f, 12, background);
    const bool paused = status == STATUS_PAUSED;
    const char* title = paused ? "Paused" : (status == STATUS_PLANTS_WIN ? "Plants win!" : "Zombies win!");
    centered(title, 500, 188, 38, highlight);
    if (paused) button(resumeButton, "Resume", mouse);
    else centered(status == STATUS_PLANTS_WIN ? "All three waves cleared" : "The house was overrun",
                  500, 268, 20, ink);
    button(restartButton, "Restart", mouse);
    button(menuButton, "Main menu", mouse);
    button(quitButton, "Exit", mouse);
}

bool handleInput(std::optional<Match>& match, Vector2 mouse, bool click, bool escape) {
    auto pressed = [&](Rectangle bounds) { return click && CheckCollisionPointRec(mouse, bounds); };
    if (!match) {
        if (pressed(startButton)) match.emplace();
        return !escape && !pressed(exitButton);
    }
    const int status = match->game.status;
    if (status == STATUS_ACTIVE) {
        if (escape || pressed(pauseButton)) match->game.status = STATUS_PAUSED;
        else if (click) handleClick(match->game, match->selected, mouse);
    } else if (status == STATUS_PAUSED && (escape || pressed(resumeButton))) {
        match->game.status = STATUS_ACTIVE;
    } else if (pressed(restartButton)) {
        match.emplace();
    } else if (escape || pressed(menuButton)) {
        match.reset();
    } else if (pressed(quitButton)) {
        return false;
    }
    return true;
}

void runGame() {
    Graphics art;
    art.loadAll();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    std::optional<Match> match;
    double previous = GetTime();
    while (!WindowShouldClose()) {
        const double now = GetTime();
        if (match) match->advance(now - previous);
        previous = now;
        const Vector2 mouse = GetMousePosition();
        if (!handleInput(match, mouse, IsMouseButtonPressed(MOUSE_BUTTON_LEFT), IsKeyPressed(KEY_ESCAPE))) break;
        BeginDrawing();
        if (!match) {
            drawMenu(art, mouse);
        } else {
            const bool active = match->game.status == STATUS_ACTIVE;
            const int frame = static_cast<int>((match->game.tick_count * tickSeconds + match->elapsed) * 10);
            drawBoard(art, match->game, active ? mouse : Vector2{-1, -1}, match->selected, frame, match->elapsed);
            if (active) button(pauseButton, "Pause", mouse);
            else drawOverlay(match->game.status, mouse);
        }
        EndDrawing();
    }
}
}
int main() {
    InitWindow(1000, 690, "Lane Defense");
    if (!IsWindowReady()) return 1;
    try {
        runGame();
    } catch (const std::exception& error) {
        TraceLog(LOG_WARNING, "%s", error.what());
        CloseWindow();
        return 1;
    }
    CloseWindow();
    return 0;
}
