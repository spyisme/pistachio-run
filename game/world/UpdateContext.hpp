#pragma once
#include "world/Types.hpp"
#include <vector>

namespace pistachio {
class Physics;
class CombatPort;
class Player;
struct UpdateContext {
    float dt;
    const Physics& physics;
    const std::vector<Rect>& platforms;
    CombatPort& combat;
    Player& player;
    const std::vector<Rect>* ledges{};
};
}
