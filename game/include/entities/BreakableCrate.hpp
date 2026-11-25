#pragma once
#include "entities/GameObject.hpp"
#include "systems/CombatTarget.hpp"
#include <string>

namespace pistachio {
class BreakableCrate final : public GameObject, public CombatTarget {
public:
    BreakableCrate(Vec position, std::string loot, int amount, bool locked);
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    Rect combatBounds() const override { return bounds(); }
    Team team() const override { return Team::Dessert; }
    bool alive() const override { return durability_ > 0; }
    bool takeDamage(Damage damage) override;
    const std::string& loot() const { return loot_; }
    int amount() const { return amount_; }
private:
    std::string loot_;
    int amount_, durability_{30};
    bool locked_;
};
}
