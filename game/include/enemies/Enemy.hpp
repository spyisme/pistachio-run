#pragma once
#include "entities/Character.hpp"
#include "systems/LootTable.hpp"
#include "ui/Animation.hpp"

namespace pistachio {
class Enemy : public Character {
public:
    ~Enemy() override = default;
    void update(UpdateContext& context) final;
    void render(Canvas& canvas) const final;
    int points() const { return points_; }
    const LootTable& loot() const { return loot_; }
    bool startDeath();
    bool deathFinished() const { return deathStarted_ && animator_.time() >= .42f; }
    virtual bool isBoss() const { return false; }
protected:
    Enemy(Vec position, Vec size, int health, int points, int contact, std::string_view art, LootTable loot,
          Ailment ailment, float effectSeconds);
    virtual void behave(UpdateContext& context) = 0;
    virtual Damage contactDamage(int away) const;
    Damage withAilment(Damage damage) const;
    virtual void drawWarning(Canvas&) const {}
    void drive(float speed, float dt);
    void showAttack(float seconds = .32f) { attackTime_ = std::max(attackTime_, seconds); }
    void face(int direction) { facing_ = direction; }
    int facing() const { return facing_; }
    float playerDx(const UpdateContext& context) const;
    float playerDy(const UpdateContext& context) const;
    bool safeAhead(const UpdateContext& context) const;
private:
    int points_, contact_;
    std::string_view art_;
    LootTable loot_;
    Ailment ailment_;
    float effectSeconds_;
    Animator animator_;
    int facing_{-1};
    float age_{}, contactTimer_{}, attackTime_{};
    bool deathStarted_{};
};
}
