#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define TWO_PI 6.283185307179586f


//----- Utils -----//
Vector2 Vector2SetMagnitude(Vector2 v, float mag);
Vector2 constrainDistance(Vector2 pos, Vector2 anchor, float constraint);
float constrainAngle(float angle, float anchor, float constraint);
float relativeAngleDiff(float angle, float anchor);
float relativeAngleDiff(float angle, float anchor);
float simplifyAngle(float angle);
// Constrain the vector to be at a certain range of the anchor
Vector2 Vector2SetMagnitude(Vector2 v, float mag) {
	Vector2 result = { 0 };

	float currentMag = sqrt(v.x * v.x + v.y * v.y);
	if (currentMag != 0) {
		result.x = (v.x / currentMag) * mag;
		result.y = (v.y / currentMag) * mag;
	} else
		return result;
	return result;
}

// Constrain the vector to be at a certain range of the anchor
Vector2 constrainDistance(Vector2 pos, Vector2 anchor, float constraint) {
  return Vector2Add(anchor, Vector2SetMagnitude(Vector2Subtract(pos, anchor), constraint));
}

// Constrain the angle to be within a certain range of the anchor
float constrainAngle(float angle, float anchor, float constraint) {
	if (fabsf(relativeAngleDiff(angle, anchor)) <= constraint) {
		return simplifyAngle(angle);
	}

	if (relativeAngleDiff(angle, anchor) > constraint) {
		return simplifyAngle(anchor - constraint);
	}

	return simplifyAngle(anchor + constraint);
}

// i.e. How many radians do you need to turn the angle to match the anchor?
float relativeAngleDiff(float angle, float anchor) {
  // Since angles are represented by values in [0, 2pi), it's helpful to rotate
  // the coordinate space such that PI is at the anchor. That way we don't have
  // to worry about the "seam" between 0 and 2pi.
  angle = simplifyAngle(angle + PI - anchor);
  anchor = PI;

  return anchor - angle;
}

// Simplify the angle to be in the range [0, 2pi)
float simplifyAngle(float angle) {
	while (angle >= TWO_PI) {
		angle -= TWO_PI;
	}

	while (angle < 0) {
		angle += TWO_PI;
	}

	return angle;
}
/////////////////////

//----- chain -----//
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

    // Initialize the chain
    chain.joints[0] = origin;
    chain.angles[0] = 0.0f;
    for (int i = 1; i < jointCount; i++) {
        chain.joints[i] = (Vector2){ chain.joints[i - 1].x, chain.joints[i - 1].y + linkSize };
        chain.angles[i] = 0.0f;
    }

    return chain;
}

// Free the memory allocated for the chain
void DestroyChain(Chain *chain) {
    free(chain->joints);
    free(chain->angles);
}

// Resolve the chain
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

// FABRIK resolution
void FabrikResolveChain(Chain *chain, Vector2 pos, Vector2 anchor) {
    // Forward pass
    chain->joints[0] = pos;
    for (int i = 1; i < chain->jointCount; i++) {
        chain->joints[i] = constrainDistance(chain->joints[i], chain->joints[i - 1], chain->linkSize);
    }

    // Backward pass
    chain->joints[chain->jointCount - 1] = anchor;
    for (int i = chain->jointCount - 2; i >= 0; i--) {
        chain->joints[i] = constrainDistance(chain->joints[i], chain->joints[i + 1], chain->linkSize);
    }
}

// Display the chain
void DisplayChain(Chain *chain) {
    for (int i = 0; i < chain->jointCount - 1; i++) {
        DrawLineEx(chain->joints[i], chain->joints[i + 1], 5, WHITE); // Thickness 5
    }

    for (int i = 0; i < chain->jointCount; i++) {
        DrawCircleV(chain->joints[i], 16, (Color){42, 44, 53, 255}); // Radius 16
    }
}
/////////////////////

//----- Snake -----//
typedef struct {
    Chain spine;
} Snake;

Snake CreateSnake(Vector2 origin) {
    Snake snake;
    snake.spine = CreateChain(origin, 48, 64, PI / 8);
    return snake;
}

void DestroySnake(Snake *snake) {
    DestroyChain(&snake->spine);
}

void ResolveSnake(Snake *snake) {
    Vector2 headPos = snake->spine.joints[0];
    Vector2 mousePos = (Vector2){ (float)GetMouseX(), (float)GetMouseY() };

    // Calculate the direction from the head to the mouse
    Vector2 direction = Vector2Subtract(mousePos, headPos);
    
    // Set a target position by moving the head towards the mouse position
    Vector2 targetPos = (Vector2){
        headPos.x + direction.x * 0.1f,  // Adjust the multiplier to control how fast the snake moves
        headPos.y + direction.y * 0.1f
    };

    // Resolve the chain to update its positions
    ResolveChain(&snake->spine, targetPos);
}

void DisplaySnake(Snake *snake) {
    // Draw body
    Vector2 prevJoint = snake->spine.joints[0];
    for (int i = 0; i < snake->spine.jointCount; i++) {
        Vector2 joint = snake->spine.joints[i];
        Vector2 nextJoint = (i + 1 < snake->spine.jointCount) ? snake->spine.joints[i + 1] : joint;
        DrawLineV(prevJoint, joint, WHITE);
        prevJoint = joint;
    }

    // Draw the head with eyes
    Vector2 head = snake->spine.joints[0];
    Vector2 offset = { 16, 0 };
    DrawCircleV((Vector2){ head.x + cosf(snake->spine.angles[0]) * offset.x, head.y + sinf(snake->spine.angles[0]) * offset.y }, 16, (Color){172, 57, 49, 255}); // Snake head

    Vector2 leftEye = { head.x - 18, head.y - 18 };
    Vector2 rightEye = { head.x + 18, head.y - 18 };
    DrawCircleV(leftEye, 12, WHITE);
    DrawCircleV(rightEye, 12, WHITE);
}

float bodyWidth(int i) {
    switch(i) {
    case 0:
        return 76;
    case 1:
        return 80;
    default:
        return 64 - i;
    }
}

float getPosX(Snake *snake, int i, float angleOffset, float lengthOffset) {
    return snake->spine.joints[i].x + cosf(snake->spine.angles[i] + angleOffset) * (bodyWidth(i) + lengthOffset);
}

float getPosY(Snake *snake, int i, float angleOffset, float lengthOffset) {
    return snake->spine.joints[i].y + sinf(snake->spine.angles[i] + angleOffset) * (bodyWidth(i) + lengthOffset);
}
////////////////////

//----- Main -----//
int main(void) {
    const int screenWidth = 1200;
    const int screenHeight = 675;
    
    InitWindow(screenWidth, screenHeight, "Snake");
    SetTargetFPS(60);

    Snake snake = CreateSnake((Vector2){ screenWidth / 2.0f, screenHeight / 2.0f });

    while (!WindowShouldClose()) {
        // Update
        ResolveSnake(&snake);

        // Draw
        BeginDrawing();
	        ClearBackground(BLUE);

	        DisplaySnake(&snake);

	        // Draw FPS
	        DrawText(TextFormat("FPS: %i", GetFPS()), 10, 20, 20, RAYWHITE);

        EndDrawing();
    }

    DestroySnake(&snake);
    CloseWindow();

    return 0;
}