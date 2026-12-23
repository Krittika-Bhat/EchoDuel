#include "Echo.hpp"
#include <cmath>

void Echo::clearAll() {
    currentEvents_.clear();
    playbackEvents_.clear();
    playbackIndex_ = 0;
    playbackTime_ = 0.0f;
}

void Echo::recordFrame(float roundTime, const InputState& input) {
    if (input.lightAttackPressed || input.heavyAttackPressed ||
        input.jumpPressed || input.dashPressed) {
        currentEvents_.push_back(EchoEvent{
            roundTime,
            input.lightAttackPressed,
            input.heavyAttackPressed,
            input.jumpPressed,
            input.dashPressed
        });
    }
}

void Echo::startPlayback() {
    playbackEvents_ = std::move(currentEvents_);
    currentEvents_.clear();
    playbackIndex_ = 0;
    playbackTime_ = 0.0f;
}

InputState Echo::getInput(float dt, float selfX, float targetX) {
    InputState out{};
    float dx = targetX - selfX;
    float dist = std::abs(dx);

    // Walk into range first
    if (dist > 85.0f) {
        out.moveX = (dx > 0.0f) ? 1.0f : -1.0f;
        return out;
    }

    if (playbackEvents_.empty()) {
        return out;
    }

    playbackTime_ += dt;

    while (playbackIndex_ < playbackEvents_.size() &&
           playbackEvents_[playbackIndex_].timestamp <= playbackTime_) {
        const EchoEvent& ev = playbackEvents_[playbackIndex_];
        out.lightAttackPressed = out.lightAttackPressed || ev.lightAttack;
        out.heavyAttackPressed = out.heavyAttackPressed || ev.heavyAttack;
        out.jumpPressed = out.jumpPressed || ev.jump;
        out.dashPressed = out.dashPressed || ev.dash;
        playbackIndex_++;
    }

    // Loop the recorded pattern if the round lasts longer than the previous one
    if (playbackIndex_ >= playbackEvents_.size()) {
        playbackIndex_ = 0;
        playbackTime_ = 0.0f;
    }

    return out;
}
