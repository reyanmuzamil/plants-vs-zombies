#include "raylib.h"

int main() {
    InitWindow(960, 540, "Lane Defense");
    if (!IsWindowReady()) return 1;

    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(DARKGREEN);
        DrawText("Press Esc to close", 24, 24, 24, RAYWHITE);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
