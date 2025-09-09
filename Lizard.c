#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <stdlib.h>

#define TWO_PI 6.283185307179586f

// Utility functions
Vector2 Vector2SetMagnitude(Vector2 v, float mag);
Vector2 constrainDistance(Vector2 pos, Vector2 anchor, float constraint);
float constrainAngle(float angle, float anchor, float constraint);
float relativeAngleDiff(float angle, float anchor);
float simplifyAngle(float angle);

Vector2 Vector2SetMagnitude(Vector2 v, float mag) {
    Vector2 result = {0};
    float currentMag = sqrtf(v.x * v.x + v.y * v.y);
    if (currentMag != 0) {
        result.x = (v.x / currentMag) * mag;
        result.y = (v.y / currentMag) * mag;
    }
    return result;
}

Vector2 constrainDistance(Vector2 pos, Vector2 anchor, float constraint) {
    return Vector2Add(anchor, Vector2SetMagnitude(Vector2Subtract(pos, anchor), constraint));
}

float constrainAngle(float angle, float anchor, float constraint) {
    if (fabsf(relativeAngleDiff(angle, anchor)) <= constraint) {
        return simplifyAngle(angle);
    }
    if (relativeAngleDiff(angle, anchor) > constraint) {
        return simplifyAngle(anchor - constraint);
    }
    return simplifyAngle(anchor + constraint);
}

float relativeAngleDiff(float angle, float anchor) {
    angle = simplifyAngle(angle + PI - anchor);
    anchor = PI;
    return anchor - angle;
}

float simplifyAngle(float angle) {
    while (angle >= TWO_PI) {
        angle -= TWO_PI;
    }
    while (angle < 0) {
        angle += TWO_PI;
    }
    return angle;
}

// Chain definition and functions
typedef struct {
    Vector2 *joints;
    float *angles;
    int jointCount;
    float linkSize;
    float angleConstraint;
} Chain;

Chain CreateChain(Vector2 origin, int jointCount, float linkSize, float angleConstraint) {
    Chain chain;
    chain.jointCount = jointCount;
    chain.linkSize = linkSize;
    chain.angleConstraint = angleConstraint;
    chain.joints = (Vector2 *)malloc(jointCount * sizeof(Vector2));
    chain.angles = (float *)malloc(jointCount * sizeof(float));
    chain.joints[0] = origin;
    chain.angles[0] = 0.0f;
    for (int i = 1; i < jointCount; i++) {
        chain.joints[i] = (Vector2){ chain.joints[i - 1].x, chain.joints[i - 1].y + linkSize };
        chain.angles[i] = 0.0f;
    }
    return chain;
}

void DestroyChain(Chain *chain) {
    free(chain->joints);
    free(chain->angles);
}

void ResolveChain(Chain *chain, Vector2 pos) {
    chain->angles[0] = atan2f(pos.y - chain->joints[0].y, pos.x - chain->joints[0].x);
    chain->joints[0] = pos;
    for (int i = 1; i < chain->jointCount; i++) {
        float curAngle = atan2f(chain->joints[i - 1].y - chain->joints[i].y, chain->joints[i - 1].x - chain->joints[i].x);
        chain->angles[i] = constrainAngle(curAngle, chain->angles[i - 1], chain->angleConstraint);
        chain->joints[i] = (Vector2){ 
            chain->joints[i - 1].x - cosf(chain->angles[i]) * chain->linkSize, 
            chain->joints[i - 1].y - sinf(chain->angles[i]) * chain->linkSize 
        };
    }
}

void FabrikResolveChain(Chain *chain, Vector2 pos, Vector2 anchor) {
    chain->joints[0] = pos;
    for (int i = 1; i < chain->jointCount; i++) {
        chain->joints[i] = constrainDistance(chain->joints[i], chain->joints[i - 1], chain->linkSize);
    }
    chain->joints[chain->jointCount - 1] = anchor;
    for (int i = chain->jointCount - 2; i >= 0; i--) {
        chain->joints[i] = constrainDistance(chain->joints[i], chain->joints[i + 1], chain->linkSize);
    }
}

void DisplayChain(Chain *chain) {
    for (int i = 0; i < chain->jointCount - 1; i++) {
        DrawLineEx(chain->joints[i], chain->joints[i + 1], 5, WHITE); // Thickness 5
    }
    for (int i = 0; i < chain->jointCount; i++) {
        DrawCircleV(chain->joints[i], 16, (Color){42, 44, 53, 255}); // Radius 16
    }
}

// Lizard definition and functions
typedef struct {
    Chain spine;
    Chain arms[4];
    Vector2 armDesired[4];
    float bodyWidth[14];
} Lizard;

Lizard CreateLizard(Vector2 origin) {
    Lizard lizard;
    lizard.spine = CreateChain(origin, 14, 64, PI/8);

    // Initialize arms
    for (int i = 0; i < 4; i++) {
        lizard.arms[i] = CreateChain(origin, 3, (i < 2) ? 52 : 36, 0);
        lizard.armDesired[i] = (Vector2){0, 0};
    }

    // Set body width
    float bodyWidth[] = {52, 58, 40, 60, 68, 71, 65, 50, 28, 15, 11, 9, 7, 7};
    for (int i = 0; i < 14; i++) {
        lizard.bodyWidth[i] = bodyWidth[i];
    }

    return lizard;
}

void DestroyLizard(Lizard *lizard) {
    DestroyChain(&lizard->spine);
    for (int i = 0; i < 4; i++) {
        DestroyChain(&lizard->arms[i]);
    }
}

float getPosX(Lizard *lizard, int i, float angleOffset, float lengthOffset) {
    return lizard->spine.joints[i].x + cosf(lizard->spine.angles[i] + angleOffset) * (lizard->bodyWidth[i] + lengthOffset);
}

float getPosY(Lizard *lizard, int i, float angleOffset, float lengthOffset) {
    return lizard->spine.joints[i].y + sinf(lizard->spine.angles[i] + angleOffset) * (lizard->bodyWidth[i] + lengthOffset);
}

void ResolveLizard(Lizard *lizard) {
    Vector2 headPos = lizard->spine.joints[0];
    Vector2 mousePos = GetMousePosition();
    Vector2 targetPos = Vector2Add(headPos, Vector2Scale(Vector2Subtract(mousePos, headPos), 0.1f)); // Slower movement
    ResolveChain(&lizard->spine, targetPos);

    for (int i = 0; i < 4; i++) {
        int side = i % 2 == 0 ? 1 : -1;
        int bodyIndex = i < 2 ? 3 : 7;
        float angle = i < 2 ? PI / 4 : PI / 3;
        Vector2 desiredPos = (Vector2){ 
            getPosX(lizard, bodyIndex, angle * side, 80), 
            getPosY(lizard, bodyIndex, angle * side, 80)
        };

        if (Vector2Distance(desiredPos, lizard->armDesired[i]) > 200) {
            lizard->armDesired[i] = desiredPos;
        }

        // Slow down arm movement with lerp factor
        Vector2 currentArmPos = lizard->arms[i].joints[0];
        Vector2 newArmPos = Vector2Lerp(currentArmPos, lizard->armDesired[i], 0.2f); // Slower interpolation
        FabrikResolveChain(&lizard->arms[i], newArmPos, (Vector2){ 
            getPosX(lizard, bodyIndex, PI / 2 * side, -20), 
            getPosY(lizard, bodyIndex, PI / 2 * side, -20)
        });
    }
}

void DisplayLizard(Lizard *lizard) {
    // Display width
    for (int i = 1; i < lizard->spine.jointCount; i++) {
        Vector2 currPos = lizard->spine.joints[i];
        // DrawLineEx(prevPos, currPos, 20, (Color){82, 121, 111, 255}); // Draw the spine as a thicker line
        DrawCircleV(currPos, lizard->bodyWidth[i], (Color){82, 121, 111, 255});
    }
    // Display arms
    for (int i = 0; i < 4; i++) {
        Vector2 shoulder = lizard->arms[i].joints[2];
        Vector2 elbow = lizard->arms[i].joints[1];
        Vector2 foot = lizard->arms[i].joints[0];

        // Simplified drawing of the arms
        DrawLineEx(shoulder, elbow, 10, WHITE);
        DrawLineEx(elbow, foot, 10, WHITE);
        DrawLineEx(shoulder, elbow, 8, (Color){82, 121, 111, 255});
        DrawLineEx(elbow, foot, 8, (Color){82, 121, 111, 255});
    }

    // Display body
    Vector2 prevPos = lizard->spine.joints[0];
    for (int i = 1; i < lizard->spine.jointCount; i++) {
        Vector2 currPos = lizard->spine.joints[i];
        DrawLineEx(prevPos, currPos, 5, (Color){82, 121, 111, 255}); // Draw the spine as a thicker line
        prevPos = currPos;
    }

    // Display eyes
    // Vector2 headPos = lizard->spine.joints[0];
    // DrawCircle((int)(headPos.x + cosf(3 * PI / 5) * 7), 
    //            (int)(headPos.y + sinf(3 * PI / 5) * 7), 
    //            12, WHITE);
    // DrawCircle((int)(headPos.x + cosf(-3 * PI / 5) * 7), 
    //            (int)(headPos.y + sinf(-3 * PI / 5) * 7), 
    //            12, WHITE);
}

int main(void) {
    const int screenWidth = 1600 * 0.75;
    const int screenHeight = 900 * 0.75;

    InitWindow(screenWidth, screenHeight, "Lizard");
    SetTargetFPS(60);

    // Create a lizard with 14 joints, each link of size 64, and an angle constraint of PI/8
    Lizard lizard = CreateLizard((Vector2){screenWidth / 2.0f, screenHeight / 2.0f});

    while (!WindowShouldClose()) {
        // Resolve the lizard's position and arms
        ResolveLizard(&lizard);

        // Draw
        BeginDrawing();
            ClearBackground(DARKGRAY);
            DrawText(TextFormat("FPS: %i", GetFPS()), 10, 20, 20, RAYWHITE);

            // Display the lizard
            DisplayLizard(&lizard);

        EndDrawing();
    }

    // Clean up
    DestroyLizard(&lizard);
    CloseWindow();

    return 0;
}
