#pragma once
#include "entities/Pickup.hpp"
#include <memory>

namespace pistachio {
class PistachioPickup final : public Pickup {
public:
    PistachioPickup(Vec position, Vec impulse = {}, bool golden = false);
private:
    int apply(Player& player) const override;
    bool golden_;
};
class LifePickup final : public Pickup {
public: LifePickup(Vec position, int lives);
private: int apply(Player& player) const override;
};
class AmmoPickup final : public Pickup {
public: AmmoPickup(Vec position, int amount, WeaponSlot slot = WeaponSlot::Gun);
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
std::unique_ptr<Pickup> makePickup(std::string_view id, Vec position, int amount);
}
