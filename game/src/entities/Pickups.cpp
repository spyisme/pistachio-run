#include "entities/Pickups.hpp"
#include "entities/Player.hpp"
#include <array>

namespace pistachio {
PistachioPickup::PistachioPickup(Vec p, Vec impulse, bool golden)
    : Pickup(p, {26, 27}, golden ? "items/golden" : "items/pistachio",
             golden ? "G" : "P", golden ? Color{255, 210, 89} : Color{202, 242, 100}, 0, impulse), golden_(golden) {}
int PistachioPickup::apply(Player& player) const { player.collectNut(); return golden_ ? 50 : 10; }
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

namespace {
template<class T> std::unique_ptr<Pickup> place(Vec p, int n) { return std::make_unique<T>(p, n); }
}
std::unique_ptr<Pickup> makePickup(std::string_view id, Vec p, int amount) {
    using Factory = std::unique_ptr<Pickup>(*)(Vec, int);
    struct Entry { std::string_view id; Factory factory; };
    static constexpr std::array<Entry, 8> entries{{
        {"life", place<LifePickup>},
        {"lotus", [](Vec position, int amount) -> std::unique_ptr<Pickup> { return std::make_unique<AmmoPickup>(position, amount); }},
        {"nutella", place<BombPickup>}, {"speed", place<SpeedBoostPickup>},
        {"jump", place<JumpBoostPickup>}, {"shield", place<ShieldPickup>},
        {"star", place<BonusScorePickup>}, {"key", place<KeyPickup>}
    }};
    if (id == "pistachio" || id == "golden")
        return std::make_unique<PistachioPickup>(p, Vec{}, id == "golden");
    for (const auto& entry : entries) if (entry.id == id) return entry.factory(p, amount);
    for (int i = 1; i < static_cast<int>(WeaponSlot::Count); ++i) {
        const auto slot = static_cast<WeaponSlot>(i);
        if (weaponSupply(slot).id == id) return std::make_unique<AmmoPickup>(p, amount, slot);
    }
    return {};
}
}
