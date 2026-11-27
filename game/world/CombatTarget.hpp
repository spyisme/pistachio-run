#pragma once
#include "world/Types.hpp"

namespace pistachio {
class CombatTarget {
public:
    virtual ~CombatTarget() = default;
    virtual Rect combatBounds() const = 0;
    virtual Team team() const = 0;
    virtual bool alive() const = 0;
    virtual bool takeDamage(Damage damage) = 0;
};
}
