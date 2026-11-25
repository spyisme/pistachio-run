#include "weapons/Weapon.hpp"
#include "systems/CombatSystem.hpp"
#include "ui/Animation.hpp"
#include <array>

namespace pistachio {
namespace {
template<class T> std::unique_ptr<Weapon> create() { return std::make_unique<T>(); }
struct WeaponEntry {
    std::unique_ptr<Weapon> (*create)();
    WeaponSupply supply;
};
constexpr std::array entries{
    WeaponEntry{&create<Fists>, {"", "F", {255, 217, 132}}},
    WeaponEntry{&create<ButterKnife>, {"knife", "K", {255, 239, 168}}},
    WeaponEntry{&create<LotusGun>, {"lotus", "L", {255, 191, 90}}},
    WeaponEntry{&create<NutellaBomb>, {"nutella", "N", {255, 136, 110}}}
};
static_assert(entries.size() == static_cast<std::size_t>(WeaponSlot::Count));
Rect reach(const AttackContext& attack, float length, float height) {
    return {attack.origin.x + (attack.facing > 0 ? 0.f : -length),
            attack.origin.y - height / 2, length, height};
}
}
Weapon::Weapon(std::string_view name, float cooldown, Pose pose, int capacity)
    : name_(name), pose_(pose), cooldown_(cooldown), capacity_(capacity) {}
void Weapon::tick(float dt) { remaining_ = std::max(0.f, remaining_ - std::max(0.f, dt)); }
void Weapon::refill(int amount) { ammo_ += std::clamp(amount, 0, capacity_ - ammo_); }
bool Weapon::attack(const AttackContext& context) {
    if (remaining_ > 0 || (!unlimited() && ammo_ == 0)) return false;
    perform(context);
    remaining_ = cooldown_;
    if (!unlimited()) --ammo_;
    context.combat.cue(Cue::Attack);
    return true;
}
Fists::Fists() : Weapon("Fists", .32f, Pose::Punch) {}
ButterKnife::ButterKnife() : Weapon("Butter Knife", .39f, Pose::Knife) {}
LotusGun::LotusGun() : Weapon("Lotus Gun", .24f, Pose::Gun, 48) {}
NutellaBomb::NutellaBomb() : Weapon("Nutella Bomb", .78f, Pose::Throw, 12) {}
void Fists::perform(const AttackContext& a) const {
    a.combat.strike(Team::Player, reach(a, 66, 57), {19, {235.f * a.facing, -105}, 0}, {255, 217, 132});
    a.combat.effect(Effect::Punch, a.origin + Vec{36.f * a.facing, 0}, {255, 226, 173});
}
void ButterKnife::perform(const AttackContext& a) const {
    a.combat.strike(Team::Player, reach(a, 97, 67), {32, {320.f * a.facing, -140}, 0}, {255, 245, 193});
    a.combat.effect(Effect::Slash, a.origin + Vec{48.f * a.facing, 0}, {215, 239, 255}, 44, a.facing);
}
void LotusGun::perform(const AttackContext& a) const {
    a.combat.launch({a.origin, {890.f * a.facing, 0}, Team::Player,
                     {24, {180.f * a.facing, -55}, 0}, {238, 154, 74}, 1.1f, 12, 0, 0, ShotStyle::Caramel});
    a.combat.effect(Effect::Muzzle, a.origin + Vec{36.f * a.facing, 0}, {255, 199, 88}, 29, a.facing);
}
void NutellaBomb::perform(const AttackContext& a) const {
    a.combat.launch({a.origin, {500.f * a.facing, -385}, Team::Player,
                     {61, {430, -260}, 0}, {186, 101, 65}, 1.05f, 17, 1150, 138, ShotStyle::Nutella});
}
std::unique_ptr<Weapon> makeWeapon(WeaponSlot slot) {
    return entries.at(static_cast<std::size_t>(slot)).create();
}
const WeaponSupply& weaponSupply(WeaponSlot slot) { return entries.at(static_cast<std::size_t>(slot)).supply; }
}
