#include "raylib.h"
#include <math.h>
#include <stdlib.h>

// Constants
#define GRID_SIZE 20
#define INITIAL_ZOOM 1.0f
#define ZOOM_STEP 0.1f
#define PAN_SPEED 5.0f
#define MAX_POINTS 1000
#define MAX_ZOOM 2.0f
#define MIN_ZOOM 0.5f
#define MENU_WIDTH 150
#define BUTTON_HEIGHT 20

// Data Structures
typedef struct {
    Vector2 points[MAX_POINTS];
    Color colors[MAX_POINTS];
    int count;
} PointStack;

// Function Prototypes
void PushPoint(PointStack *stack, Vector2 point, Color color);
Vector2 PopPoint(PointStack *stack);
void HandleInput(Vector2 *gridOffset, float *zoom, PointStack *pointStack, Color *currentColor, bool *showMenu, Rectangle *colorButtons, Color *colors, int colorCount, bool *darkMode, Rectangle darkModeButton);
void DrawCustomGrid(Vector2 gridOffset, float zoom, bool showMenu, bool darkMode, int screenWidth, int screenHeight);
void DrawPoints(PointStack *pointStack, Vector2 gridOffset, float zoom, bool darkMode, int screenWidth, int screenHeight);
void DrawMenu(Color *colors, Rectangle *colorButtons, int colorCount, bool showMenu, bool darkMode, Rectangle darkModeButton, int screenWidth, int screenHeight);

// Function Definitions
void PushPoint(PointStack *stack, Vector2 point, Color color) {
    if (stack->count < MAX_POINTS) {
        stack->points[stack->count] = point;
        stack->colors[stack->count] = color;
        stack->count++;
    }
}

Vector2 PopPoint(PointStack *stack) {
    if (stack->count > 0) {
        stack->count--;
        return stack->points[stack->count];
    }
    return (Vector2){0, 0};
}

void HandleInput(Vector2 *gridOffset, float *zoom, PointStack *pointStack, Color *currentColor, bool *showMenu, Rectangle *colorButtons, Color *colors, int colorCount, bool *darkMode, Rectangle darkModeButton) {
    if (IsKeyPressed(KEY_M)) {
        *showMenu = !*showMenu;
    }

    if (*showMenu) {
        if (CheckCollisionPointRec(GetMousePosition(), darkModeButton) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            *darkMode = !*darkMode;
        }

        for (int i = 0; i < colorCount; i++) {
            if (CheckCollisionPointRec(GetMousePosition(), colorButtons[i]) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                *currentColor = colors[i];
            }
        }
    }

    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
        Vector2 mouseDelta = GetMouseDelta();
        gridOffset->x += mouseDelta.x / *zoom;
        gridOffset->y += mouseDelta.y / *zoom;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mousePos = GetMousePosition();
        Vector2 worldPos = { (mousePos.x - GetScreenWidth() / 2 - gridOffset->x) / *zoom,
                              (mousePos.y - GetScreenHeight() / 2 - gridOffset->y) / *zoom };
        if (*showMenu && CheckCollisionPointRec(mousePos, 
            (Rectangle){ GetScreenWidth() - MENU_WIDTH, 0, MENU_WIDTH, GetScreenHeight() })) {
            return; // Avoid placing points in the menu area
        }
        PushPoint(pointStack, worldPos, *currentColor);
    }

    if (IsMouseButtonPressed(MOUSE_MIDDLE_BUTTON)) {
        *zoom = INITIAL_ZOOM;
        *gridOffset = (Vector2){ 0, 0 };
    }

    float scroll = GetMouseWheelMove();
    *zoom += scroll * ZOOM_STEP;
    if (*zoom > MAX_ZOOM) *zoom = MAX_ZOOM;
    if (*zoom < MIN_ZOOM) *zoom = MIN_ZOOM;

    if (IsKeyPressed(KEY_Z) && IsKeyDown(KEY_LEFT_CONTROL)) {
        PopPoint(pointStack);
    }
}

void DrawCustomGrid(Vector2 gridOffset, float zoom, bool showMenu, bool darkMode, int screenWidth, int screenHeight) {
    int menuWidth = showMenu ? MENU_WIDTH : 0;
    Color gridColor = darkMode ? GRAY : LIGHTGRAY;

    for (float x = fmod(gridOffset.x, GRID_SIZE * zoom); x < screenWidth - menuWidth; x += GRID_SIZE * zoom)
        DrawLine(x, 0, x, screenHeight, gridColor);

    for (float y = fmod(gridOffset.y, GRID_SIZE * zoom); y < screenHeight; y += GRID_SIZE * zoom)
        DrawLine(0, y, screenWidth - menuWidth, y, gridColor);
}

void DrawPoints(PointStack *pointStack, Vector2 gridOffset, float zoom, bool darkMode, int screenWidth, int screenHeight) {
    for (int i = 0; i < pointStack->count; i++) {
        Vector2 screenPos = { (pointStack->points[i].x * zoom + gridOffset.x) + screenWidth / 2,
                              (pointStack->points[i].y * zoom + gridOffset.y) + screenHeight / 2 };
        float pointSize = 5.0f * zoom;
        DrawCircleV(screenPos, pointSize / 2, pointStack->colors[i]);
    }
}

void DrawMenu(Color *colors, Rectangle *colorButtons, int colorCount, bool showMenu, bool darkMode, Rectangle darkModeButton, int screenWidth, int screenHeight) {
    if (showMenu) {
        Color menuColor = darkMode ? GRAY : LIGHTGRAY;
        DrawRectangle(screenWidth - MENU_WIDTH, 0, MENU_WIDTH, screenHeight, menuColor);

        DrawText("Colors:", screenWidth - MENU_WIDTH + 10, 10, 10, WHITE);
        for (int i = 0; i < colorCount; i++) {
            DrawRectangleRec(colorButtons[i], colors[i]);
        }

        DrawRectangleRec(darkModeButton, darkMode ? DARKGREEN : GRAY);
        DrawText("Dark Mode", darkModeButton.x + 5, darkModeButton.y + (darkModeButton.height * 0.3), 10, WHITE);
    }
}

int main(void) {
    // Initialization
    const int initialWidth = 800;
    const int initialHeight = 600;
    InitWindow(initialWidth, initialHeight, "Infinite Grid Canvas");
    SetTargetFPS(60);

    Vector2 gridOffset = { 0, 0 };
    float zoom = INITIAL_ZOOM;
    PointStack pointStack = {0};
    Color currentColor = RED;
    bool showMenu = false;
    bool darkMode = false;

    Rectangle colorButtons[6];
    Color colors[] = { RED, GREEN, BLUE, YELLOW, MAGENTA, SKYBLUE };
    int colorCount = sizeof(colors) / sizeof(colors[0]);

    // Main game loop
    while (!WindowShouldClose()) {
        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();

        // Update button positions based on the current screen size
        for (int i = 0; i < colorCount; i++) {
            colorButtons[i] = (Rectangle){ screenWidth - MENU_WIDTH + 10, 30 + i * (BUTTON_HEIGHT + 5), MENU_WIDTH - 20, BUTTON_HEIGHT };
        }
        Rectangle darkModeButton = { screenWidth - MENU_WIDTH + 10, 30 + colorCount * (BUTTON_HEIGHT + 5), MENU_WIDTH - 20, BUTTON_HEIGHT };

        HandleInput(&gridOffset, &zoom, &pointStack, &currentColor, &showMenu, colorButtons, colors, colorCount, &darkMode, darkModeButton);

        BeginDrawing();
            ClearBackground(darkMode ? DARKGRAY : RAYWHITE);

            DrawCustomGrid(gridOffset, zoom, showMenu, darkMode, screenWidth, screenHeight);
            DrawPoints(&pointStack, gridOffset, zoom, darkMode, screenWidth, screenHeight);
            DrawMenu(colors, colorButtons, colorCount, showMenu, darkMode, darkModeButton, screenWidth, screenHeight);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
