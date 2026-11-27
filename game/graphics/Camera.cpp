#include "graphics/Camera.hpp"
#include <cmath>

namespace pistachio {
namespace { constexpr float deathShakeSeconds = .38f; }
void Camera::startDeathShake() { shakeTime_ = deathShakeSeconds; }
float Camera::deathFlash() const {
    const float fade = shakeTime_ / deathShakeSeconds;
    return fade * fade;
}
void Camera::snap(float target, float width) {
    left_ = std::clamp(target - viewWidth * .43f, 0.f, std::max(0.f, width - viewWidth));
}
void Camera::update(float target, float lookAhead, float width, float dt) {
    const float desired = std::clamp(target + lookAhead - viewWidth * .43f, 0.f,
                                     std::max(0.f, width - viewWidth));
    left_ += (desired - left_) * (1.f - std::exp(-5.8f * dt));
}
void Camera::tickShake(float dt) {
    shakeTime_ = std::max(0.f, shakeTime_ - dt);
    const float elapsed = deathShakeSeconds - shakeTime_;
    const float strength = 6.f * shakeTime_ / deathShakeSeconds;
    shakeOffset_ = {std::sin(elapsed * 79) * strength, std::sin(elapsed * 61) * strength * .45f};
}
}
