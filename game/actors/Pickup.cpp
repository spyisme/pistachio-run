#include "actors/Pickup.hpp"
#include "actors/Player.hpp"
#include "graphics/Canvas.hpp"
#include "world/Combat.hpp"
#include "world/Physics.hpp"
#include "world/UpdateContext.hpp"
#include <cmath>

namespace pistachio {
Pickup::Pickup(Vec position, Vec size, std::string_view art, std::string_view label, Color color,
               int amount, Vec impulse)
    : GameObject(position, size), art_(art), label_(label), color_(color), amount_(std::max(0, amount)),
      velocity_(impulse), recovery_(position), physicsDriven_(impulse.x != 0 || impulse.y != 0) {}
void Pickup::update(UpdateContext& ctx) {
    age_ += ctx.dt;
    if (physicsDriven_ && !settled_) {
        velocity_.y += 940 * ctx.dt;
        const auto motion = ctx.physics.move(bounds(), velocity_, ctx.dt, ctx.platforms, ctx.ledges);
        setPosition(motion.position);
        if (motion.wall) velocity_.x *= -.45f;
        if (motion.velocity.y != velocity_.y) {
            if (motion.grounded) {
                velocity_.x *= .63f;
                velocity_.y *= -.41f;
                settled_ = std::abs(velocity_.y) < 47;
            } else {
                velocity_.y = 0;
            }
        }
        if (position().y > 770) {
            setPosition(recovery_);
            velocity_ = {};
        }
    }
    if (!collected_ && ctx.player.alive() && (!physicsDriven_ || age_ > .12f) &&
        bounds().overlaps(ctx.player.bounds())) {
        score_ = apply(ctx.player);
        ctx.combat.cue(Cue::Pickup);
        collected_ = true;
    }
}
void Pickup::render(Canvas& canvas) const {
    auto c = bounds().center();
    if (!physicsDriven_) c.y += std::sin(age_ * 4) * 5;
    const auto radius = bounds().w * .48f;
    canvas.disc(c, radius * 1.35f, {color_.r, color_.g, color_.b, 32});
    if (canvas.sprite(art_, {c.x - radius, c.y - radius, radius * 2, radius * 2}, age_, false, false)) return;
    canvas.polygon({{c.x, c.y - radius}, {c.x + radius, c.y},
                    {c.x, c.y + radius}, {c.x - radius, c.y}}, color_);
    canvas.text({c.x - static_cast<float>(label_.size()) * 4, c.y - 6}, label_, 12, {32, 32, 49});
}

PistachioPickup::PistachioPickup(Vec p, Vec impulse, bool golden)
    : Pickup(p, {26, 27}, golden ? "items/golden" : "items/pistachio",
             golden ? "G" : "P", golden ? Color{255, 210, 89} : Color{202, 242, 100}, 0, impulse), golden_(golden) {}
int PistachioPickup::apply(Player& player) const { player.collectNut(); return golden_ ? 50 : 10; }

namespace {
class LifePickup final : public Pickup {
public: LifePickup(Vec position, int lives);
private: int apply(Player& player) const override;
};
class AmmoPickup final : public Pickup {
public: AmmoPickup(Vec position, int amount, WeaponSlot slot);
private:
    int apply(Player& player) const override;
    WeaponSlot slot_;
};
class BombPickup final : public Pickup {
public: BombPickup(Vec position, int amount);
private: int apply(Player& player) const override;
};
class SpeedBoostPickup final : public Pickup {
public: SpeedBoostPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
class JumpBoostPickup final : public Pickup {
public: JumpBoostPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
class ShieldPickup final : public Pickup {
public: ShieldPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
class BonusScorePickup final : public Pickup {
public: BonusScorePickup(Vec position, int points);
private: int apply(Player& player) const override;
};
class KeyPickup final : public Pickup {
public: KeyPickup(Vec position, int amount);
private: int apply(Player& player) const override;
};

LifePickup::LifePickup(Vec position, int lives)
    : Pickup(position, {43, 47}, "items/health", lives > 1 ? "+2" : "+1",
             lives > 1 ? Color{252, 192, 117} : Color{154, 238, 152}, lives) {}
int LifePickup::apply(Player& player) const { player.restoreLives(amount()); return 0; }
AmmoPickup::AmmoPickup(Vec p, int n, WeaponSlot slot)
    : Pickup(p, {43, 47}, slot == WeaponSlot::Knife ? "weapons/knife" : "items/ammo",
             weaponSupply(slot).symbol, weaponSupply(slot).color, n), slot_(slot) {}
int AmmoPickup::apply(Player& p) const { p.obtain(slot_, amount()); return 0; }
BombPickup::BombPickup(Vec p, int n) : Pickup(p, {43, 47}, "items/bomb", "N", {255, 136, 110}, n) {}
int BombPickup::apply(Player& p) const { p.obtain(WeaponSlot::Bomb, amount()); return 0; }
SpeedBoostPickup::SpeedBoostPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/speed", "S", {255, 208, 120}, n) {}
int SpeedBoostPickup::apply(Player& p) const { p.boost(PowerUp::Speed, static_cast<float>(amount())); return 0; }
JumpBoostPickup::JumpBoostPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/jump", "J", {174, 226, 252}, n) {}
int JumpBoostPickup::apply(Player& p) const { p.boost(PowerUp::Jump, static_cast<float>(amount())); return 0; }
ShieldPickup::ShieldPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/shield", "D", {129, 219, 255}, n) {}
int ShieldPickup::apply(Player& p) const { p.boost(PowerUp::Shield, static_cast<float>(amount())); return 0; }
BonusScorePickup::BonusScorePickup(Vec p, int n) : Pickup(p, {38, 42}, "items/star", "*", {255, 220, 106}, n) {}
int BonusScorePickup::apply(Player&) const { return amount(); }
KeyPickup::KeyPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/key", "K", {249, 204, 93}, n) {}
int KeyPickup::apply(Player& p) const { p.collectKeys(amount()); return 0; }

}

std::unique_ptr<Pickup> makePickup(std::string_view id, Vec position, int amount) {
    if (id == "pistachio" || id == "golden")
        return std::make_unique<PistachioPickup>(position, Vec{}, id == "golden");
    if (id == "life") return std::make_unique<LifePickup>(position, amount);
    if (id == "nutella") return std::make_unique<BombPickup>(position, amount);
    if (id == "speed") return std::make_unique<SpeedBoostPickup>(position, amount);
    if (id == "jump") return std::make_unique<JumpBoostPickup>(position, amount);
    if (id == "shield") return std::make_unique<ShieldPickup>(position, amount);
    if (id == "star") return std::make_unique<BonusScorePickup>(position, amount);
    if (id == "key") return std::make_unique<KeyPickup>(position, amount);
    for (int i = 1; i < static_cast<int>(WeaponSlot::Count); ++i) {
        const auto slot = static_cast<WeaponSlot>(i);
        if (weaponSupply(slot).id == id) return std::make_unique<AmmoPickup>(position, amount, slot);
    }
    return {};
}
}
