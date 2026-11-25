#pragma once
#include "entities/GameObject.hpp"
#include "systems/CombatTarget.hpp"

namespace pistachio {
class Character : public GameObject, public CombatTarget {
public:
    Character(Vec position, Vec size, int maxHealth, Team team);
    ~Character() override = default;
    int health() const { return health_; }
    int maxHealth() const { return maxHealth_; }
    bool alive() const override { return health_ > 0; }
    bool grounded() const { return grounded_; }
    bool hitWall() const { return hitWall_; }
    bool invulnerable() const { return immunity_ > 0; }
    bool slowed() const { return slow_ > 0; }
    bool hurting() const { return stun_ > 0; }
    Vec velocity() const { return velocity_; }
    Team team() const override { return team_; }
    Rect combatBounds() const override { return bounds(); }
    void heal(int amount);
    bool takeDamage(Damage damage) override;
protected:
    bool applyDamage(Damage damage, bool ignoreImmunity);
    void advanceTimers(float dt);
    void move(UpdateContext& context);
    void steer(float target, float acceleration, float dt);
    void leap(float speed);
    void relocate(Vec position);
    void grantImmunity(float seconds);
    virtual int mitigate(int damage) const { return damage; }
    virtual float immunityDuration() const { return .16f; }
private:
    const int maxHealth_;
    int health_;
    Team team_;
    Vec velocity_{};
    float immunity_{}, stun_{}, slow_{};
    bool grounded_{}, hitWall_{};
};
}
