#pragma once
#include "world/Types.hpp"
#include <vector>

namespace pistachio {
struct AnimationFrame { int x, y, w, h; Vec pivot; };
class Animation {
public:
    Animation(std::vector<AnimationFrame> frames, float fps, bool looping);
    const AnimationFrame& frame(float seconds) const;
private:
    std::vector<AnimationFrame> frames_;
    float fps_;
    bool looping_;
};

enum class Pose { Idle, Run, Jump, Attack, Knife, Gun, Punch, Throw, Hurt, Death };
class Animator {
public:
    void advance(Pose pose, float dt, bool restart = false);
    std::string_view clip() const;
    float time() const { return time_; }
private:
    Pose pose_{Pose::Idle};
    float time_{};
};
}
