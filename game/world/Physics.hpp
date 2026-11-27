#pragma once
#include "world/Types.hpp"
#include <vector>

namespace pistachio {
struct Motion {
    Vec position, velocity;
    bool grounded{}, wall{};
};
class Physics {
public:
    Motion move(Rect body, Vec velocity, float dt, const std::vector<Rect>& solids,
                const std::vector<Rect>* ledges = nullptr) const;
    static constexpr float gravity = 1850.f;
};
}
