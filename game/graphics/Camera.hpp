#pragma once
#include "world/Types.hpp"

namespace pistachio {
class Camera {
public:
    void snap(float target, float worldWidth);
    void update(float target, float lookAhead, float worldWidth, float dt);
    float left() const { return left_; }
    Vec shakeOffset() const { return shakeOffset_; }
    float deathFlash() const;
    void startDeathShake();
    void tickShake(float dt);
private:
    float left_{}, shakeTime_{};
    Vec shakeOffset_{};
};
}
