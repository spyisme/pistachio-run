#pragma once
#include "entities/GameObject.hpp"
#include "systems/CombatSystem.hpp"
#include <vector>

namespace pistachio {
class Projectile final : public GameObject {
public:
    explicit Projectile(Shot shot);
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    void collide(const std::vector<CombatTarget*>& targets, CombatPort& combat);
    bool expired() const { return expired_; }
private:
    void impact(CombatPort& combat);
    Shot shot_;
    Rect traveled_{};
    bool expired_{}, hitWall_{};
};
}
