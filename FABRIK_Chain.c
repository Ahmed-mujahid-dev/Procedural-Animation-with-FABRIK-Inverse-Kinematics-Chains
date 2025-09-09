#include <raylib.h>
#include <raymath.h>
#include <math.h>

#define POINTS 3
#define LINK_LENGTH 50
#define BALL_RADIUS 5
#define CIRCLE_RADIUS LINK_LENGTH

typedef struct {
    Vector2 position;
    bool visible;
} Circle;

void ConstrainDistance(Vector2 *point, Vector2 anchor, float distance) {
    Vector2 direction = Vector2Normalize(Vector2Subtract(*point, anchor));
    *point = Vector2Add(Vector2Scale(direction, distance), anchor);
}

void InitializeChain(Vector2 chain[], Circle joints[], Circle circles[], Vector2 start) {
    for (int i = 0; i < POINTS; i++) {
        chain[i] = (Vector2){ start.x + i * LINK_LENGTH, start.y };
        joints[i] = (Circle){ chain[i], false };
        circles[i] = (Circle){ chain[i], false };
    }
}

void UpdateChain(Vector2 chain[], Vector2 mousePos) {
    chain[0] = mousePos;

    // Forward reaching
    for (int i = 0; i < POINTS - 1; i++) {
        ConstrainDistance(&chain[i + 1], chain[i], LINK_LENGTH);
    }

    // Backward reaching
    chain[POINTS - 1] = (Vector2){ GetScreenWidth() / 2, GetScreenHeight() / 2 };
    for (int i = POINTS - 1; i > 0; i--) {
        ConstrainDistance(&chain[i - 1], chain[i], LINK_LENGTH);
    }
}

void DrawChain(Vector2 chain[]) {
    for (int i = 0; i < POINTS - 1; i++) {
        DrawLineV(chain[i], chain[i + 1], BLACK);
    }
}

void DrawJoints(Circle joints[]) {
    for (int i = 0; i < POINTS; i++) {
        DrawCircleV(joints[i].position, BALL_RADIUS, BLACK);
    }
}

void DrawCircles(Circle circles[], bool drawAsLines) {
    for (int i = 0; i < POINTS; i++) {
        if (circles[i].visible) {
            if (drawAsLines) {
                DrawCircleLines(circles[i].position.x, circles[i].position.y, CIRCLE_RADIUS, BLACK);
            } else {
                DrawCircleV(circles[i].position, CIRCLE_RADIUS, BLACK);
            }
        }
    }
}

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 600;

    InitWindow(screenWidth, screenHeight, "FABRIK Chain Simulation");
    SetTargetFPS(60);

    Vector2 chain[POINTS];
    Circle joints[POINTS];
    Circle circles[POINTS];

    Vector2 start = (Vector2){ screenWidth / 2, screenHeight / 2 };
    InitializeChain(chain, joints, circles, start);

    while (!WindowShouldClose()) {
        Vector2 mousePos = GetMousePosition();
        bool mouseDown = IsMouseButtonDown(MOUSE_LEFT_BUTTON);

        // Update chain and circle visibility
        UpdateChain(chain, mousePos);
        for (int i = 0; i < POINTS; i++) {
            circles[i].visible = mouseDown;
            joints[i].position = chain[i];
            circles[i].position = chain[i];
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawChain(chain);
        DrawJoints(joints);
        DrawCircles(circles, mouseDown);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
