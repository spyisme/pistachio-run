#pragma once
#include "core/Types.hpp"
#include <vector>

namespace pistachio {
class PhysicsSystem;
class CombatPort;
class Player;
struct UpdateContext {
    float dt;
    const PhysicsSystem& physics;
    const std::vector<Rect>& platforms;
    CombatPort& combat;
    Player& player;
    const std::vector<Rect>* ledges{};
};
}
