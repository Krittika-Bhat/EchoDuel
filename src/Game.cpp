#include "Game.hpp"
#include "Input.hpp"
#include <cmath>
#include <raylib.h>
#include <string>

Game::Game()
    : player_(Vector2{200.0f, kFloorY - 90.0f}, SKYBLUE, true),
      opponent_(Vector2{750.0f, kFloorY - 90.0f}, Color{230, 100, 90, 255}, false) {
    InitWindow(kScreenWidth, kScreenHeight, "Echo Duel");
    InitAudioDevice();
    SetTargetFPS(60);

    lightHitSound_ = createImpactSound(220.0f, 0.08f);
    heavyHitSound_ = createImpactSound(110.0f, 0.16f);
}

Game::~Game() {
    UnloadSound(lightHitSound_);
    UnloadSound(heavyHitSound_);
    CloseAudioDevice();
    CloseWindow();
}

void Game::run() {
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        update(dt);
        draw();
    }
}

Sound Game::createImpactSound(float freqHz, float durationSec) const {
    const int sampleRate = 44100;
    const int sampleCount = static_cast<int>(sampleRate * durationSec);
    short* samples = static_cast<short*>(MemAlloc(sampleCount * sizeof(short)));

    for (int i = 0; i < sampleCount; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = 1.0f - (static_cast<float>(i) / sampleCount);
        float wave = std::sin(2.0f * 3.14159265f * freqHz * t);
        samples[i] = static_cast<short>(wave * envelope * 14000.0f);
    }

    Wave wave{};
    wave.frameCount = sampleCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

void Game::startRound(int round) {
    roundNumber_ = round;
    roundTime_ = 0.0f;
    phase_ = GamePhase::Fighting;
    phaseTimer_ = 0.0f;
    aiActionTimer_ = 0.4f;
    aiBlockTimer_ = 0.0f;
    player_.reset(Vector2{200.0f, kFloorY - 90.0f}, true);
    opponent_.reset(Vector2{750.0f, kFloorY - 90.0f}, false);

    if (round == 1) {
        echo_.clearAll();
        opponent_.setColor(Color{230, 100, 90, 255});
        opponent_.setDamageMultiplier(1.0f);
    } else {
        echo_.startPlayback();
        opponent_.setColor(PURPLE);
        opponent_.setDamageMultiplier(1.0f + static_cast<float>(round - 2) * 0.15f);
    }
}

void Game::resolveHit(Fighter& attacker, Fighter& defender) {
    if (auto hitbox = attacker.getActiveHitbox()) {
        if (!attacker.hasHitCurrentAttack() && defender.isAlive() &&
            CheckCollisionRecs(*hitbox, defender.getHurtbox())) {
            int dmg = attacker.getCurrentAttackDamage();
            bool isHeavy = (dmg >= 20);

            defender.takeDamage(dmg, attacker.getCurrentAttackStun());
            attacker.markAttackHit();

            hitStopTimer_ = isHeavy ? 0.10f : 0.05f;
            shakeTimer_ = isHeavy ? 0.22f : 0.12f;
            shakeIntensity_ = isHeavy ? 10.0f : 5.0f;
            PlaySound(isHeavy ? heavyHitSound_ : lightHitSound_);
        }
    }
}

InputState Game::computeSimpleAI(float dt) {
    InputState ai{};
    if (!opponent_.isAlive() || !player_.isAlive()) {
        return ai;
    }

    float dx = player_.getCenterX() - opponent_.getCenterX();
    float dist = std::abs(dx);

    if (aiBlockTimer_ > 0.0f) {
        aiBlockTimer_ -= dt;
        ai.blockHeld = true;
        return ai;
    }

    // Walk into attack range
    if (dist > 82.0f) {
        ai.moveX = (dx > 0.0f) ? 1.0f : -1.0f;
        return ai;
    }

    // In range: cycle through simple actions on a cooldown
    aiActionTimer_ -= dt;
    if (aiActionTimer_ <= 0.0f) {
        int choice = aiPatternIndex_ % 4;
        aiPatternIndex_++;

        if (choice == 0 || choice == 2) {
            ai.lightAttackPressed = true;
            aiActionTimer_ = 0.55f;
        } else if (choice == 1) {
            ai.heavyAttackPressed = true;
            aiActionTimer_ = 0.85f;
        } else {
            aiBlockTimer_ = 0.45f;
            aiActionTimer_ = 0.50f;
        }
    }

    return ai;
}

void Game::update(float dt) {
    if (shakeTimer_ > 0.0f) {
        shakeTimer_ -= dt;
    }

    if (hitStopTimer_ > 0.0f) {
        hitStopTimer_ -= dt;
        return;
    }

    if (phase_ == GamePhase::RoundOver) {
        phaseTimer_ -= dt;
        if (phaseTimer_ <= 0.0f) {
            startRound(roundNumber_ + 1);
        }
        return;
    }

    if (phase_ == GamePhase::GameOver) {
        if (IsKeyPressed(KEY_R)) {
            startRound(1);
        }
        return;
    }

    roundTime_ += dt;
    InputState playerInput = readPlayerInput();
    echo_.recordFrame(roundTime_, playerInput);

    InputState aiInput = (roundNumber_ == 1)
        ? computeSimpleAI(dt)
        : echo_.getInput(dt, opponent_.getCenterX(), player_.getCenterX());

    player_.update(dt, playerInput, kFloorY, static_cast<float>(kScreenWidth));
    opponent_.update(dt, aiInput, kFloorY, static_cast<float>(kScreenWidth));

    resolveHit(player_, opponent_);
    resolveHit(opponent_, player_);

    if (!opponent_.isAlive()) {
        phase_ = GamePhase::RoundOver;
        phaseTimer_ = 2.0f;
    } else if (!player_.isAlive()) {
        phase_ = GamePhase::GameOver;
    }
}

void Game::drawBar(int x, int y, int width, int height, float ratio, Color fillColor) const {
    DrawRectangle(x, y, width, height, Color{40, 40, 52, 255});
    DrawRectangle(x, y, static_cast<int>(width * ratio), height, fillColor);
    DrawRectangleLines(x, y, width, height, LIGHTGRAY);
}

void Game::draw() const {
    BeginDrawing();
    ClearBackground(Color{24, 24, 34, 255});

    Camera2D cam{};
    cam.zoom = 1.0f;
    if (shakeTimer_ > 0.0f) {
        int mag = static_cast<int>(shakeIntensity_);
        cam.offset = Vector2{
            static_cast<float>(GetRandomValue(-mag, mag)),
            static_cast<float>(GetRandomValue(-mag, mag))
        };
    }

    BeginMode2D(cam);
    // Arena floor
    DrawRectangle(0, static_cast<int>(kFloorY), kScreenWidth, kScreenHeight - static_cast<int>(kFloorY), Color{52, 54, 72, 255});
    DrawLine(0, static_cast<int>(kFloorY), kScreenWidth, static_cast<int>(kFloorY), LIGHTGRAY);

    player_.draw();
    opponent_.draw();
    EndMode2D();

    // Player HUD
    DrawText("Player", 40, 26, 18, RAYWHITE);
    drawBar(40, 48, 320, 20, static_cast<float>(player_.getHealth()) / player_.getMaxHealth(), SKYBLUE);
    drawBar(40, 74, 240, 12, player_.getStamina() / player_.getMaxStamina(), GOLD);

    // Opponent HUD
    std::string oppLabel = (roundNumber_ == 1)
        ? "AI Opponent (Round 1)"
        : "Echo (Round " + std::to_string(roundNumber_) + ")";
    Color oppColor = (roundNumber_ == 1) ? Color{230, 100, 90, 255} : PURPLE;
    DrawText(oppLabel.c_str(), kScreenWidth - 360, 26, 18, RAYWHITE);
    drawBar(kScreenWidth - 360, 48, 320, 20, static_cast<float>(opponent_.getHealth()) / opponent_.getMaxHealth(), oppColor);
    drawBar(kScreenWidth - 280, 74, 240, 12, opponent_.getStamina() / opponent_.getMaxStamina(), GOLD);

    // Center round indicator
    std::string roundText = "ROUND " + std::to_string(roundNumber_);
    DrawText(roundText.c_str(), kScreenWidth / 2 - MeasureText(roundText.c_str(), 24) / 2, 42, 24, RAYWHITE);

    // Phase overlays
    if (phase_ == GamePhase::RoundOver) {
        std::string msg = "ROUND " + std::to_string(roundNumber_) + " WON!";
        DrawText(msg.c_str(), kScreenWidth / 2 - MeasureText(msg.c_str(), 44) / 2, 230, 44, GOLD);
    } else if (phase_ == GamePhase::GameOver) {
        const char* msg = "DEFEAT";
        const char* sub = "Press R to Restart";
        DrawText(msg, kScreenWidth / 2 - MeasureText(msg, 52) / 2, 210, 52, RED);
        DrawText(sub, kScreenWidth / 2 - MeasureText(sub, 24) / 2, 275, 24, RAYWHITE);
    }

    DrawText("A/D Move | W/Space Jump | Shift Dash | S/Down/L Block | J Light | K Heavy", 20, kScreenHeight - 35, 18, RAYWHITE);
    EndDrawing();
}
