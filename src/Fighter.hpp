#pragma once

#include "Input.hpp"
#include <optional>
#include <raylib.h>

enum class AttackType {
    None,
    Light,
    Heavy
};

enum class FighterState {
    Idle,
    Moving,
    Jumping,
    Attacking,
    Blocking,
    Stunned
};

class Fighter {
public:
    Fighter(Vector2 startPos, Color color, bool facingRight = true);

    void update(float dt, const InputState& input, float floorY, float arenaWidth);
    void draw() const;
    void reset(Vector2 startPos, bool facingRight);

    float getCenterX() const { return position_.x + size_.x * 0.5f; }
    Rectangle getHurtbox() const;
    std::optional<Rectangle> getActiveHitbox() const;

    int getCurrentAttackDamage() const;
    float getCurrentAttackStun() const;
    bool hasHitCurrentAttack() const { return hasHitCurrentAttack_; }
    void markAttackHit() { hasHitCurrentAttack_ = true; }

    void takeDamage(int amount, float stunDuration);
    void setDamageMultiplier(float mult) { damageMultiplier_ = mult; }
    void setColor(Color color) { color_ = color; }
    int getHealth() const { return health_; }
    int getMaxHealth() const { return maxHealth_; }
    float getStamina() const { return stamina_; }
    float getMaxStamina() const { return maxStamina_; }
    bool isAlive() const { return health_ > 0; }
    FighterState getState() const { return state_; }
    const char* getStateName() const;

private:
    void startAttack(AttackType type);
    void startDash(float dir);
    bool consumeStamina(float amount);

    Vector2 position_;
    Vector2 velocity_{0.0f, 0.0f};
    Vector2 size_{50.0f, 90.0f};
    Color color_;
    bool isGrounded_ = false;
    bool facingRight_ = true;

    FighterState state_ = FighterState::Idle;
    float stateTimer_ = 0.0f;

    int maxHealth_ = 100;
    int health_ = 100;
    float damageMultiplier_ = 1.0f;

    float maxStamina_ = 100.0f;
    float stamina_ = 100.0f;

    AttackType currentAttack_ = AttackType::None;
    float attackTimer_ = 0.0f;
    bool hasHitCurrentAttack_ = false;

    float dashTimer_ = 0.0f;
    float dashDir_ = 1.0f;
    float animTime_ = 0.0f;

    static constexpr float kMoveSpeed = 320.0f;
    static constexpr float kDashSpeed = 720.0f;
    static constexpr float kDashDuration = 0.15f;
    static constexpr float kJumpSpeed = 580.0f;
    static constexpr float kGravity = 1500.0f;

    static constexpr float kStaminaRegen = 22.0f;
    static constexpr float kLightCost = 15.0f;
    static constexpr float kHeavyCost = 30.0f;
    static constexpr float kDashCost = 25.0f;

    static constexpr float kLightDuration = 0.22f;
    static constexpr float kHeavyDuration = 0.48f;
    static constexpr int kLightDamage = 10;
    static constexpr int kHeavyDamage = 25;
    static constexpr float kLightStun = 0.24f;
    static constexpr float kHeavyStun = 0.42f;
};
