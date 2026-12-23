#include "Input.hpp"
#include <raylib.h>

InputState readPlayerInput() {
    InputState input{};

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        input.moveX -= 1.0f;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        input.moveX += 1.0f;
    }

    input.jumpPressed = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_SPACE);
    input.dashPressed = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT);
    input.blockHeld = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_L);
    input.lightAttackPressed = IsKeyPressed(KEY_J);
    input.heavyAttackPressed = IsKeyPressed(KEY_K);
    return input;
}
