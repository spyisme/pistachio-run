#include "entities/Player.hpp"
#include "core/UpdateContext.hpp"
#include "systems/CombatSystem.hpp"
#include "ui/Art.hpp"
#include "ui/Canvas.hpp"
#include <cmath>

namespace pistachio {
namespace {
std::size_t index(WeaponSlot slot) { return static_cast<std::size_t>(slot); }
}
Player::Player(Vec spawn) : Character(spawn, {42, 62}, startingLives, Team::Player) {
    obtain(WeaponSlot::Fists, 0);
}
void Player::obtain(WeaponSlot slot, int ammo) {
    auto& item = inventory_.at(index(slot));
    if (!item) {
        item = makeWeapon(slot);
        selected_ = slot;
    }
    item->refill(ammo);
}
bool Player::unlocked(WeaponSlot slot) const { return inventory_.at(index(slot)) != nullptr; }
const Weapon& Player::weapon() const { return *inventory_[index(selected_)]; }
int Player::ammo(WeaponSlot slot) const {
    const auto& equipped = inventory_.at(index(slot));
    return equipped ? equipped->ammo() : 0;
}
bool Player::useKey() {
    if (keys_ == 0) return false;
    --keys_;
    return true;
}
void Player::boost(PowerUp type, float seconds) {
    auto& timer = powers_.at(static_cast<std::size_t>(type));
    timer = std::max(timer, std::clamp(seconds, 0.f, 60.f));
}
bool Player::takeDamage(Damage damage) {
    if (damage.points <= 0 || remaining(PowerUp::Shield) > 0) return false;
    damage.points = 1;
    if (!Character::takeDamage(damage)) return false;
    if (damage.ailment != Ailment::None) {
        ailment_ = damage.ailment;
        ailmentTime_ = damage.ailmentSeconds;
        ailmentCallout_ = .95f;
    }
    return true;
}
bool Player::takeFallDamage() { return applyDamage({1, {}, 0}, true); }
void Player::respawn(Vec checkpoint) {
    relocate(checkpoint);
    grantImmunity(1.2f);
    coyote_ = jumpBuffer_ = swing_ = 0;
    ailment_ = Ailment::None;
    ailmentTime_ = ailmentCallout_ = 0;
}
void Player::update(UpdateContext& ctx) {
    if (!alive()) {
        animator_.advance(Pose::Death, ctx.dt);
        return;
    }
    advanceTimers(ctx.dt);
    ailmentTime_ = std::max(0.f, ailmentTime_ - ctx.dt);
    ailmentCallout_ = std::max(0.f, ailmentCallout_ - ctx.dt);
    if (ailmentTime_ == 0) ailment_ = Ailment::None;
    for (auto& timer : powers_) timer = std::max(0.f, timer - ctx.dt);
    for (auto& item : inventory_) if (item) item->tick(ctx.dt);
    if (controls_.slot >= 0 && controls_.slot < static_cast<int>(WeaponSlot::Count)) {
        const auto slot = static_cast<WeaponSlot>(controls_.slot);
        if (unlocked(slot)) selected_ = slot;
    }
    const int input = std::clamp(controls_.move, -1, 1);
    if (input) facing_ = input;
    float speed = remaining(PowerUp::Speed) > 0 ? 1.28f : 1.f;
    if (ailment_ == Ailment::Sticky) speed *= .72f;
    const bool sprint = controls_.sprint && ailment_ != Ailment::Singed;
    float acceleration = grounded() ? 2860.f : 1820.f;
    if (ailment_ == Ailment::Dazed && !grounded()) acceleration *= .54f;
    if (ailment_ == Ailment::Unsteady && grounded()) acceleration *= .43f;
    steer(input * (sprint ? 460.f : 310.f) * speed, acceleration, ctx.dt);
    coyote_ = grounded() ? .10f : std::max(0.f, coyote_ - ctx.dt);
    jumpBuffer_ = controls_.jump ? .13f : std::max(0.f, jumpBuffer_ - ctx.dt);
    if (coyote_ > 0 && jumpBuffer_ > 0) {
        const float jump = remaining(PowerUp::Jump) > 0 ? 915.f : 790.f;
        leap(ailment_ == Ailment::Heavy ? jump * .78f : jump);
        coyote_ = jumpBuffer_ = 0;
        ctx.combat.cue(Cue::Jump);
    }
    move(ctx);
    swing_ = std::max(0.f, swing_ - ctx.dt);
    bool attacked = false;
    const bool blockedAttack = ailment_ == Ailment::Jammed && selected_ == WeaponSlot::Gun;
    if (controls_.attack && !blockedAttack) {
        const Vec origin = bounds().center() + Vec{facing_ * 16.f, 1};
        attacked = inventory_[index(selected_)]->attack({origin, facing_, ctx.combat});
        if (attacked) {
            attackPose_ = weapon().attackPose();
            swing_ = .22f;
        }
    }
    const Pose motion = !grounded() ? Pose::Jump : std::abs(velocity().x) > 25 ? Pose::Run : Pose::Idle;
    const Pose pose = hurting() ? Pose::Hurt : swing_ > 0 ? attackPose_ : motion;
    animator_.advance(pose, ctx.dt, attacked);
    age_ += ctx.dt;
}
void Player::render(Canvas& canvas) const {
    const bool flash = invulnerable() && static_cast<int>(age_ * 18) % 2 == 0;
    drawPlayer(canvas, bounds(), age_, facing_, flash, grounded(), std::abs(velocity().x) > 25,
               selected_, swing_, animator_.clip(), animator_.time());
    if (alive() && remaining(PowerUp::Shield) > 0)
        canvas.disc(bounds().center(), 38, {123, 205, 247, 47});
    if (alive() && slowed()) {
        const auto b = bounds();
        canvas.box({b.x - 4, b.bottom() - 7, b.w + 8, 6}, {129, 238, 249, 175});
    }
    if (alive() && ailment_ != Ailment::None && ailmentCallout_ > 0) {
        const auto& info = ailmentInfo(ailment_);
        const float width = static_cast<float>(info.label.size()) * 14.f;
        const Vec label{bounds().center().x - width / 2, bounds().y - 37 - (1.f - ailmentCallout_) * 21};
        canvas.box({label.x - 8, label.y - 5, width + 16, 29}, {30, 25, 45, 229});
        canvas.text(label, info.label, 19, info.color);
    }
}
}
