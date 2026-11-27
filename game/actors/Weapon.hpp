#pragma once
#include "world/Types.hpp"
#include <memory>

namespace pistachio {
class CombatPort;
enum class Pose;
struct AttackContext { Vec origin; int facing; CombatPort& combat; };

class Weapon {
public:
    virtual ~Weapon() = default;
    std::string_view name() const { return name_; }
    int ammo() const { return ammo_; }
    bool unlimited() const { return capacity_ == 0; }
    Pose attackPose() const { return pose_; }
    float remainingCooldown() const { return remaining_; }
    void tick(float dt);
    void refill(int amount);
    bool attack(const AttackContext& context);
protected:
    Weapon(std::string_view name, float cooldown, Pose pose, int capacity = 0);
    virtual void perform(const AttackContext& context) const = 0;
private:
    std::string_view name_;
    Pose pose_;
    float cooldown_, remaining_{};
    int capacity_, ammo_{};
};

class Fists final : public Weapon {
public: Fists();
private: void perform(const AttackContext& context) const override;
};
class ButterKnife final : public Weapon {
public: ButterKnife();
private: void perform(const AttackContext& context) const override;
};
class LotusGun final : public Weapon {
public: LotusGun();
private: void perform(const AttackContext& context) const override;
};
class NutellaBomb final : public Weapon {
public: NutellaBomb();
private: void perform(const AttackContext& context) const override;
};
struct WeaponSupply {
    std::string_view id, symbol;
    Color color;
};
const WeaponSupply& weaponSupply(WeaponSlot slot);
std::unique_ptr<Weapon> makeWeapon(WeaponSlot slot);
}
