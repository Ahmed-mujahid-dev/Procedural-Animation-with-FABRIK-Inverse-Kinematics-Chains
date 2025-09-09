#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <stdlib.h>

#define TWO_PI 6.283185307179586f
#define DEFAULT_LINK_SIZE 64.0f
#define DEFAULT_BODY_WIDTH 20.0f
#define MAX_BODY_WIDTH 71.0f
#define ARM_LINK_SIZE 52.0f
#define ARM_ANGLE (PI / 4)
#define SLOW_MOTION_FACTOR 0.1f
#define SLOW_INTERPOLATION_FACTOR 0.2f
#define LINE_THICKNESS 5.0f
#define CIRCLE_RADIUS 5.0f
#define CHAIN_ANGLE_CONSTRAINT (PI / 4)

// Body width defaults based on spine length
static const float bodyWidthDefaults[] = {25, 60};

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
        DrawLineEx(chain->joints[i], chain->joints[i + 1], LINE_THICKNESS, WHITE);
    }
    for (int i = 0; i < chain->jointCount; i++) {
        DrawCircleV(chain->joints[i], CIRCLE_RADIUS, (Color){42, 44, 53, 255});
    }
}

// Spider definition and functions
typedef struct {
    Chain spine;
    Chain *arms; // Pointer for dynamic arms
    int armCount; // Number of arms
    Vector2 *armDesired; // Desired positions for arms
    float *bodyWidth; // Body width
    float *armLinkSizes; // Link sizes for arms
    int *armSegments; // Which segments have arms
} Spider;

Spider CreateSpider(Vector2 origin, int armCount, int *armSegments, int spineLength, float *armLinkSizes) {
    Spider spider;
    spider.spine = CreateChain(origin, spineLength, DEFAULT_LINK_SIZE, CHAIN_ANGLE_CONSTRAINT);
    spider.armCount = armCount;

    // Dynamically allocate arms and their desired positions
    spider.arms = (Chain *)malloc(armCount * sizeof(Chain));
    spider.armDesired = (Vector2 *)malloc(armCount * sizeof(Vector2));
    spider.armSegments = armSegments;
    spider.armLinkSizes = (float *)malloc(armCount * sizeof(float));

    // Initialize arms with specified link sizes or default values
    for (int i = 0; i < armCount; i++) {
        float linkSize;
        if (armLinkSizes != NULL && armLinkSizes[i] > 0) {
            linkSize = armLinkSizes[i]; // Use specified size
        } else {
            linkSize = ARM_LINK_SIZE; // Use default size
        }
        spider.arms[i] = CreateChain(origin, 3, linkSize, 0);
        spider.armDesired[i] = (Vector2){0, 0};
        spider.armLinkSizes[i] = linkSize; // Store the link size
    }

    // Set body width (dynamically allocated)
    spider.bodyWidth = (float *)malloc(spineLength * sizeof(float));
    for (int i = 0; i < spineLength; i++) {
        spider.bodyWidth[i] = (i < sizeof(bodyWidthDefaults) / sizeof(bodyWidthDefaults[0])) ? bodyWidthDefaults[i] : DEFAULT_BODY_WIDTH;
    }

    return spider;
}


void DestroySpider(Spider *spider) {
    DestroyChain(&spider->spine);
    for (int i = 0; i < spider->armCount; i++) {
        DestroyChain(&spider->arms[i]);
    }
    free(spider->arms);
    free(spider->armDesired);
    free(spider->armSegments);
    free(spider->bodyWidth);
}

float getPosX(Spider *spider, int i, float angleOffset, float lengthOffset) {
    return spider->spine.joints[i].x + cosf(spider->spine.angles[i] + angleOffset) * (spider->bodyWidth[i] + lengthOffset);
}

float getPosY(Spider *spider, int i, float angleOffset, float lengthOffset) {
    return spider->spine.joints[i].y + sinf(spider->spine.angles[i] + angleOffset) * (spider->bodyWidth[i] + lengthOffset);
}

void ResolveSpider(Spider *spider) {
    Vector2 headPos = spider->spine.joints[0];
    Vector2 mousePos = GetMousePosition();
    Vector2 targetPos = Vector2Add(headPos, Vector2Scale(Vector2Subtract(mousePos, headPos), SLOW_MOTION_FACTOR));
    ResolveChain(&spider->spine, targetPos);

    float baseSpread = 10.0f; // Base spread amount
    float randomOffsetFactor = 10.0f; // Increased randomness factor for more natural spread

    // Loop for outer arms
    for (int i = 0; i < spider->armCount; i++) {
        int bodyIndex = spider->armSegments[i];

        // Ensure bodyIndex is within valid range
        if (bodyIndex >= spider->spine.jointCount) continue;

        // Determine how many arms are attached to the current joint
        int armCountAtJoint = 0;
        for (int j = 0; j < spider->armCount; j++) {
            if (spider->armSegments[j] == bodyIndex) {
                armCountAtJoint++;
            }
        }

        // If there are arms at this joint, calculate desired positions
        if (armCountAtJoint > 0) {
            for (int j = 0; j < armCountAtJoint; j++) {
                int innerIndex = i + j; // Ensure this is within bounds

                // Prevent accessing out of bounds
                if (innerIndex >= spider->armCount) break;

                int side = (innerIndex % 2 == 0) ? 1 : -1;

                // Calculate a random offset for natural spread
                float randomOffset = ((float)rand() / RAND_MAX) * randomOffsetFactor - (randomOffsetFactor / 2.0f);

                // Calculate desired position with more natural spread
                Vector2 desiredPos = (Vector2){ 
                    getPosX(spider, bodyIndex, ARM_ANGLE * side, 80) + (baseSpread * side * j) + randomOffset, 
                    getPosY(spider, bodyIndex, ARM_ANGLE * side, 80) + randomOffset
                };

                // Update desired position and resolve
                if (Vector2Distance(desiredPos, spider->armDesired[innerIndex]) > 200) {
                    spider->armDesired[innerIndex] = desiredPos;
                }

                Vector2 currentArmPos = spider->arms[innerIndex].joints[0];
                Vector2 newArmPos = Vector2Lerp(currentArmPos, spider->armDesired[innerIndex], SLOW_INTERPOLATION_FACTOR);
                FabrikResolveChain(&spider->arms[innerIndex], newArmPos, (Vector2){ 
                    getPosX(spider, bodyIndex, PI / 2 * side, -20), 
                    getPosY(spider, bodyIndex, PI / 2 * side, -20)
                });
            }
            // Skip to the next group of arms
            i += armCountAtJoint - 1; // Adjust outer loop index accordingly
        }
    }
}

void DisplaySpiderDebug(Spider *spider);
void DisplaySpider(Spider *spider) {
    // DisplayChain(&spider->spine);

    // Display the chains and the arm counts
    for (int i = 0; i < spider->armCount; i++) {
        DisplayChain(&spider->arms[i]);
    }

    for (int i = 0; i < spider->spine.jointCount; i++) {
        DrawCircleV(spider->spine.joints[i], spider->bodyWidth[i] * 0.75, (Color){42, 44, 53, 255});
    }

    // DisplaySpiderDebug(spider);
}

void DisplaySpiderDebug(Spider *spider) {
    // Array to count arms attached to each joint
    int *armCounts = (int *)calloc(spider->spine.jointCount, sizeof(int));

    // Count arms attached to each joint
    for (int i = 0; i < spider->armCount; i++) {
        int bodyIndex = spider->armSegments[i];
        armCounts[bodyIndex]++;
    }

    // Draw the arm counts above the corresponding joints
    for (int i = 0; i < spider->spine.jointCount; i++) {
        DrawText(TextFormat("%d", armCounts[i]), 
                 spider->spine.joints[i].x, 
                 spider->spine.joints[i].y - 20, // Adjust to position above the joint
                 20, WHITE);
    }

    free(armCounts);
}


int main(void) {
    const int screenWidth = 1600 * 0.75;
    const int screenHeight = 900 * 0.75;

    InitWindow(screenWidth, screenHeight, "Spider");
    SetTargetFPS(60);

    int armSegments[] = {0,0, 1,1, 1,1, 1,1, 1,1}; // Example arm segments
    float armLinkSizes[] = {30,30, 40,40, 40,40, 40,40, 40,40}; // Example link sizes for each arm
    int spineLength = 2; // Length of the spine
    int armCount = sizeof(armSegments) / sizeof(armSegments[0]);

    Spider spider = CreateSpider((Vector2){screenWidth / 2.0f, screenHeight / 2.0f}, armCount, armSegments, spineLength, armLinkSizes);

    while (!WindowShouldClose()) {
        ResolveSpider(&spider);

        BeginDrawing();
            ClearBackground(DARKGRAY);
            DrawText(TextFormat("FPS: %i", GetFPS()), 10, 20, 20, RAYWHITE);
            DisplaySpider(&spider);
        EndDrawing();
    }

    DestroySpider(&spider);
    CloseWindow();

    return 0;
}
