#pragma once

#include "Echo.hpp"
#include "Fighter.hpp"

enum class GamePhase {
    Fighting,
    RoundOver,
    GameOver
};

class Game {
public:
    Game();
    ~Game();

    void run();

private:
    void update(float dt);
    void draw() const;

    void startRound(int round);
    void resolveHit(Fighter& attacker, Fighter& defender);
    InputState computeSimpleAI(float dt);
    void drawBar(int x, int y, int width, int height, float ratio, Color fillColor) const;
    Sound createImpactSound(float freqHz, float durationSec) const;

    static constexpr int kScreenWidth = 1000;
    static constexpr int kScreenHeight = 600;
    static constexpr float kFloorY = 500.0f;

    Fighter player_;
    Fighter opponent_;
    Echo echo_;

    GamePhase phase_ = GamePhase::Fighting;
    int roundNumber_ = 1;
    float roundTime_ = 0.0f;
    float phaseTimer_ = 0.0f;

    float aiActionTimer_ = 0.4f;
    float aiBlockTimer_ = 0.0f;
    int aiPatternIndex_ = 0;

    float hitStopTimer_ = 0.0f;
    float shakeTimer_ = 0.0f;
    float shakeIntensity_ = 0.0f;

    Sound lightHitSound_{};
    Sound heavyHitSound_{};
};
