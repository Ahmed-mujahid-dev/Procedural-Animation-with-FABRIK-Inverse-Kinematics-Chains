#include <raylib.h>
#include <raymath.h>
#include <math.h>

#define CHAIN_LENGTH 30
#define SCALE 10

typedef struct {
	Vector2 position;
	float size;
	Color color;
} Point;

// Constrain the point to be within a specified distance from the anchor
Vector2 ConstrainDistance(Vector2 point, Vector2 anchor, float distance) {
    Vector2 direction = Vector2Subtract(point, anchor);
    float length = sqrt(direction.x * direction.x + direction.y * direction.y);

    if (length > distance) {
        direction = Vector2Normalize(direction);
        direction = Vector2Scale(direction, distance);
        return Vector2Add(direction, anchor);
    }
    return point;  // Return the original point if within distance
}

// Update the chain of points based on the mouse position
void UpdateChain(Point chain[CHAIN_LENGTH], Vector2 mouse_pos) {
    // Update the first point in the chain based on mouse position
    chain[0].position = ConstrainDistance(chain[0].position, mouse_pos, chain[0].size * SCALE);

    // Update the rest of the points in the chain
    for (int i = 1; i < CHAIN_LENGTH; i++) {
        chain[i].position = ConstrainDistance(chain[i].position, chain[i - 1].position, (chain[i].size > chain[i - 1].size) ? chain[i].size * SCALE : chain[i - 1].size * SCALE);
    }
}

void DrawFace(Vector2 head_pos, Vector2 head_direction, float head_size) {
    // Vector2Normalize the head direction
    Vector2 direction = Vector2Normalize(head_direction);
    // Perpendicular vector for eye placement
    Vector2 perpendicular = (Vector2){-direction.y, direction.x};


    float tongue_size = head_size * 0.15;
    Vector2 tongue_pos = Vector2Add(head_pos, Vector2Scale(direction, -head_size * 0.8));
    DrawCircle(tongue_pos.x, tongue_pos.y, tongue_size, RED);


    // Eye size and distances
    float eye_size = head_size * 0.15;
    float eye_distance = head_size * 0.5; // Distance from head center to eyes

    Vector2 left_eye_pos = Vector2Add(head_pos, Vector2Scale(perpendicular, eye_distance));
    Vector2 right_eye_pos = Vector2Add(head_pos, Vector2Scale(perpendicular, -eye_distance));
    left_eye_pos = Vector2Add(left_eye_pos, Vector2Scale(direction, -eye_distance));
    right_eye_pos = Vector2Add(right_eye_pos, Vector2Scale(direction, -eye_distance));

    // Draw the sclera (white part of the eyes)
    DrawCircle(left_eye_pos.x, left_eye_pos.y, eye_size, WHITE);
    DrawCircle(right_eye_pos.x, right_eye_pos.y, eye_size, WHITE);


    float pupil_size = eye_size * 0.4; 
    float pupil_offset = eye_size * -0.3;

    Vector2 left_pupil_pos = Vector2Add(left_eye_pos, Vector2Scale(direction, pupil_offset));
    Vector2 right_pupil_pos = Vector2Add(right_eye_pos, Vector2Scale(direction, pupil_offset));

    // Draw the pupils (black part of the eyes)
    DrawCircle(left_pupil_pos.x, left_pupil_pos.y, pupil_size, BLACK);
    DrawCircle(right_pupil_pos.x, right_pupil_pos.y, pupil_size, BLACK);
}


// Draw the chain of points and circles around each point
void DrawChainDebug(Point chain[CHAIN_LENGTH]) {
    for (int i = CHAIN_LENGTH; i >= 0; i--) {
        DrawCircleLines(chain[i].position.x, chain[i].position.y, chain[i].size * SCALE, BLUE);
        DrawCircle(chain[i].position.x, chain[i].position.y, chain[i].size, RED);
    }
}
void DrawChain(Point chain[CHAIN_LENGTH]) {
    for (int i = CHAIN_LENGTH; i >= 0; i--) {
        DrawCircle(chain[i].position.x, chain[i].position.y, chain[i].size * SCALE, chain[i].color);
    }
    // Draw lines connecting the points in the chain
    for (int i = 1; i < CHAIN_LENGTH; i++) {
        DrawLine(chain[i - 1].position.x, chain[i - 1].position.y, chain[i].position.x, chain[i].position.y, RED);
    }

    // Draw the eyes
    DrawFace(chain[0].position, Vector2Subtract(chain[1].position, chain[0].position), chain[0].size * SCALE);
    DrawChainDebug(chain);
}

int main(void) {
    // Initialization
    const int initialWidth = 1600;
    const int initialHeight = 900;

    Point chain[CHAIN_LENGTH] = 
       			   {{{400, 300}, 7.0f, {0, 0xFF, 0, 0xFF}},
    				{{400, 300}, 5.0f, {0, 0xDD, 0, 0xFF}},
    				{{400, 300}, 5.0f, {0, 0xCC, 0, 0xFF}},
    				{{400, 300}, 5.0f, {0, 0xBB, 0, 0xFF}},
    				{{400, 300}, 5.0f, {0, 0xAA, 0, 0xFF}}};  // Initialize chain points

    for (int i = 1; i < CHAIN_LENGTH; i++) {
        chain[i].position = (Vector2){400,300};
        chain[i].size = 5.0f;
        chain[i].color = (Color){0, 55, 0, 0xFF};
        if (i < 200)
            chain[i].color = (Color){0, 0xFF - (i * (255/CHAIN_LENGTH)), 0, 0xFF};
    }

    bool darkMode = true;

    InitWindow(initialWidth, initialHeight, "Constraints chain");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        // Get mouse position
        Vector2 mouse_pos = GetMousePosition();

        // Update chain based on mouse position
        UpdateChain(chain, mouse_pos);

        BeginDrawing();
            ClearBackground(darkMode ? DARKGRAY : RAYWHITE);
            DrawChain(chain);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
