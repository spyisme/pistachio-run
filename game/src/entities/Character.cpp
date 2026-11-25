#include "entities/Character.hpp"
#include "core/UpdateContext.hpp"
#include "systems/PhysicsSystem.hpp"

namespace pistachio {
Character::Character(Vec position, Vec size, int maxHealth, Team team)
    : GameObject(position, size), maxHealth_(std::max(1, maxHealth)), health_(maxHealth_), team_(team) {}
void Character::heal(int amount) {
    if (alive()) health_ += std::clamp(amount, 0, maxHealth_ - health_);
}
bool Character::takeDamage(Damage damage) { return applyDamage(damage, false); }
bool Character::applyDamage(Damage damage, bool ignoreImmunity) {
    if (!alive() || (!ignoreImmunity && invulnerable()) || damage.points <= 0) return false;
    health_ -= std::clamp(mitigate(damage.points), 0, health_);
    immunity_ = immunityDuration();
    stun_ = team_ == Team::Player ? .16f : .09f;
    slow_ = std::max(slow_, damage.slowSeconds);
    velocity_ = damage.impulse;
    return true;
}
void Character::advanceTimers(float dt) {
    immunity_ = std::max(0.f, immunity_ - dt);
    stun_ = std::max(0.f, stun_ - dt);
    slow_ = std::max(0.f, slow_ - dt);
}
void Character::steer(float target, float acceleration, float dt) {
    if (stun_ > 0) return;
    if (slowed()) target *= .54f;
    const auto change = acceleration * dt;
    velocity_.x += std::clamp(target - velocity_.x, -change, change);
}
void Character::leap(float speed) {
    if (stun_ > 0) return;
    velocity_.y = -speed;
    grounded_ = false;
}
void Character::relocate(Vec position) {
    setPosition(position);
    velocity_ = {};
    stun_ = slow_ = 0;
    grounded_ = hitWall_ = false;
}
void Character::grantImmunity(float seconds) { immunity_ = std::max(immunity_, seconds); }
void Character::move(UpdateContext& context) {
    velocity_.y = std::min(velocity_.y + PhysicsSystem::gravity * context.dt, 1040.f);
    const auto result = context.physics.move(bounds(), velocity_, context.dt, context.platforms, context.ledges);
    setPosition(result.position);
    velocity_ = result.velocity;
    grounded_ = result.grounded;
    hitWall_ = result.wall;
}
}
