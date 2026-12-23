#pragma once

struct InputState {
    float moveX = 0.0f;      // -1.0 (left), 0.0 (none), +1.0 (right)
    bool jumpPressed = false;
    bool dashPressed = false;
    bool blockHeld = false;
    bool lightAttackPressed = false;
    bool heavyAttackPressed = false;
};

// Reads the player's keyboard input for the current frame.
InputState readPlayerInput();
