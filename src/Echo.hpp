#pragma once

#include "Input.hpp"
#include <vector>

struct EchoEvent {
    float timestamp = 0.0f;
    bool lightAttack = false;
    bool heavyAttack = false;
    bool jump = false;
    bool dash = false;
};

class Echo {
public:
    void clearAll();
    void recordFrame(float roundTime, const InputState& input);
    void startPlayback();

    InputState getInput(float dt, float selfX, float targetX);
    bool hasPlayback() const { return !playbackEvents_.empty(); }

private:
    std::vector<EchoEvent> currentEvents_;
    std::vector<EchoEvent> playbackEvents_;
    std::size_t playbackIndex_ = 0;
    float playbackTime_ = 0.0f;
};
