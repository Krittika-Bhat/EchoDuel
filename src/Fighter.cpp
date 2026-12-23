#include "Fighter.hpp"
#include <algorithm>
#include <cmath>

Fighter::Fighter(Vector2 startPos, Color color, bool facingRight)
    : position_(startPos), color_(color), facingRight_(facingRight) {}

void Fighter::reset(Vector2 startPos, bool facingRight) {
    position_ = startPos;
    velocity_ = Vector2{0.0f, 0.0f};
    facingRight_ = facingRight;
    isGrounded_ = false;
    state_ = FighterState::Idle;
    stateTimer_ = 0.0f;
    health_ = maxHealth_;
    stamina_ = maxStamina_;
    currentAttack_ = AttackType::None;
    attackTimer_ = 0.0f;
    hasHitCurrentAttack_ = false;
    dashTimer_ = 0.0f;
}

bool Fighter::consumeStamina(float amount) {
    if (stamina_ < amount) {
        return false;
    }
    stamina_ -= amount;
    return true;
}

void Fighter::startAttack(AttackType type) {
    float cost = (type == AttackType::Light) ? kLightCost : kHeavyCost;
    if (!consumeStamina(cost)) {
        return;
    }
    currentAttack_ = type;
    hasHitCurrentAttack_ = false;
    attackTimer_ = (type == AttackType::Light) ? kLightDuration : kHeavyDuration;
    state_ = FighterState::Attacking;
}

void Fighter::startDash(float dir) {
    if (!consumeStamina(kDashCost)) {
        return;
    }
    dashDir_ = (dir != 0.0f) ? (dir > 0.0f ? 1.0f : -1.0f) : (facingRight_ ? 1.0f : -1.0f);
    dashTimer_ = kDashDuration;
}

void Fighter::update(float dt, const InputState& input, float floorY, float arenaWidth) {
    animTime_ += dt;
    if (!isAlive()) {
        velocity_.x = 0.0f;
        state_ = FighterState::Stunned;
    } else {
        // Regenerate stamina when not attacking, dashing, or stunned
        if (state_ != FighterState::Attacking && state_ != FighterState::Stunned && dashTimer_ <= 0.0f) {
            stamina_ = std::min(maxStamina_, stamina_ + kStaminaRegen * dt);
        }

        // Handle active dash
        if (dashTimer_ > 0.0f) {
            dashTimer_ -= dt;
            velocity_.x = dashDir_ * kDashSpeed;
        } else if (state_ == FighterState::Stunned) {
            velocity_.x = 0.0f;
            stateTimer_ -= dt;
            if (stateTimer_ <= 0.0f) {
                state_ = isGrounded_ ? FighterState::Idle : FighterState::Jumping;
            }
        } else if (state_ == FighterState::Attacking) {
            attackTimer_ -= dt;
            velocity_.x = input.moveX * kMoveSpeed * 0.35f;
            if (attackTimer_ <= 0.0f) {
                currentAttack_ = AttackType::None;
                attackTimer_ = 0.0f;
                state_ = isGrounded_ ? FighterState::Idle : FighterState::Jumping;
            }
        } else if (input.blockHeld && isGrounded_) {
            state_ = FighterState::Blocking;
            velocity_.x = 0.0f;
        } else {
            // Normal movement / jumping / starting actions
            if (input.dashPressed) {
                startDash(input.moveX);
            }

            if (dashTimer_ <= 0.0f) {
                velocity_.x = input.moveX * kMoveSpeed;
                if (input.moveX > 0.0f) facingRight_ = true;
                else if (input.moveX < 0.0f) facingRight_ = false;
            }

            if (input.jumpPressed && isGrounded_) {
                velocity_.y = -kJumpSpeed;
                isGrounded_ = false;
            }

            if (input.lightAttackPressed) {
                startAttack(AttackType::Light);
            } else if (input.heavyAttackPressed) {
                startAttack(AttackType::Heavy);
            } else if (!isGrounded_) {
                state_ = FighterState::Jumping;
            } else if (input.moveX != 0.0f) {
                state_ = FighterState::Moving;
            } else {
                state_ = FighterState::Idle;
            }
        }
    }

    // Apply gravity
    velocity_.y += kGravity * dt;

    // Integrate position
    position_.x += velocity_.x * dt;
    position_.y += velocity_.y * dt;

    // Keep fighter inside horizontal arena bounds
    position_.x = std::clamp(position_.x, 0.0f, arenaWidth - size_.x);

    // Floor collision
    if (position_.y + size_.y >= floorY) {
        position_.y = floorY - size_.y;
        velocity_.y = 0.0f;
        isGrounded_ = true;
        if (state_ == FighterState::Jumping) {
            state_ = FighterState::Idle;
        }
    } else {
        isGrounded_ = false;
    }
}

Rectangle Fighter::getHurtbox() const {
    return Rectangle{position_.x, position_.y, size_.x, size_.y};
}

std::optional<Rectangle> Fighter::getActiveHitbox() const {
    if (state_ != FighterState::Attacking || currentAttack_ == AttackType::None || !isAlive()) {
        return std::nullopt;
    }

    float width = (currentAttack_ == AttackType::Light) ? 42.0f : 62.0f;
    float height = (currentAttack_ == AttackType::Light) ? 26.0f : 36.0f;
    float y = position_.y + 24.0f;
    float x = facingRight_ ? (position_.x + size_.x) : (position_.x - width);

    return Rectangle{x, y, width, height};
}

int Fighter::getCurrentAttackDamage() const {
    int base = 0;
    if (currentAttack_ == AttackType::Light) base = kLightDamage;
    else if (currentAttack_ == AttackType::Heavy) base = kHeavyDamage;
    return static_cast<int>(base * damageMultiplier_);
}

float Fighter::getCurrentAttackStun() const {
    if (currentAttack_ == AttackType::Light) return kLightStun;
    if (currentAttack_ == AttackType::Heavy) return kHeavyStun;
    return 0.0f;
}

void Fighter::takeDamage(int amount, float stunDuration) {
    if (!isAlive()) return;

    if (state_ == FighterState::Blocking) {
        int chipDamage = std::max(1, amount / 4);
        health_ = std::max(0, health_ - chipDamage);
        return;
    }

    health_ = std::max(0, health_ - amount);
    currentAttack_ = AttackType::None;
    attackTimer_ = 0.0f;
    dashTimer_ = 0.0f;
    state_ = FighterState::Stunned;
    stateTimer_ = stunDuration;
}

const char* Fighter::getStateName() const {
    switch (state_) {
        case FighterState::Idle: return "IDLE";
        case FighterState::Moving: return "MOVING";
        case FighterState::Jumping: return "JUMPING";
        case FighterState::Attacking: return "ATTACKING";
        case FighterState::Blocking: return "BLOCKING";
        case FighterState::Stunned: return "STUNNED";
    }
    return "";
}

void Fighter::draw() const {
    Color bodyColor = color_;
    if (!isAlive()) {
        bodyColor = Color{90, 90, 100, 255};
    } else if (state_ == FighterState::Stunned) {
        bodyColor = Color{255, 255, 255, 255};
    }

    // Procedural animation offsets
    float bobY = (state_ == FighterState::Idle) ? std::sin(animTime_ * 4.5f) * 2.5f : 0.0f;
    float strideX = (state_ == FighterState::Moving) ? std::sin(animTime_ * 14.0f) * 6.0f : 0.0f;
    float lungeX = (state_ == FighterState::Attacking) ? (facingRight_ ? 8.0f : -8.0f) : 0.0f;
    float squashY = (state_ == FighterState::Jumping) ? -6.0f : 0.0f;

    Rectangle bodyRect{
        position_.x + lungeX,
        position_.y + bobY - squashY * 0.5f,
        size_.x,
        size_.y + squashY
    };
    DrawRectangleRec(bodyRect, bodyColor);

    // Animated legs
    float legY = bodyRect.y + bodyRect.height - 14.0f;
    DrawRectangle(static_cast<int>(bodyRect.x + 6.0f + strideX), static_cast<int>(legY), 14, 14, Color{30, 30, 40, 255});
    DrawRectangle(static_cast<int>(bodyRect.x + bodyRect.width - 20.0f - strideX), static_cast<int>(legY), 14, 14, Color{30, 30, 40, 255});

    // Facing indicator (visor)
    float visorX = facingRight_ ? (bodyRect.x + bodyRect.width - 14.0f) : (bodyRect.x + 4.0f);
    DrawRectangle(static_cast<int>(visorX), static_cast<int>(bodyRect.y + 14.0f), 10, 8, RAYWHITE);

    // Blocking shield indicator
    if (state_ == FighterState::Blocking) {
        float shieldX = facingRight_ ? (position_.x + size_.x + 4.0f) : (position_.x - 10.0f);
        DrawRectangle(static_cast<int>(shieldX), static_cast<int>(position_.y + 10.0f), 6, static_cast<int>(size_.y - 20.0f), Color{120, 210, 255, 220});
    }

    // Active hitbox
    if (auto hitbox = getActiveHitbox()) {
        Color hitColor = (currentAttack_ == AttackType::Light)
            ? Color{255, 220, 80, 180}
            : Color{255, 90, 60, 180};
        DrawRectangleRec(*hitbox, hitColor);
    }

    // State label above fighter
    DrawText(getStateName(), static_cast<int>(position_.x), static_cast<int>(position_.y - 20.0f), 14, LIGHTGRAY);
}
