#pragma once
#include "actors/Character.hpp"
#include "actors/Weapon.hpp"
#include "graphics/Animation.hpp"
#include <array>

namespace pistachio {
enum class PowerUp { Speed, Jump, Shield, Count };
class Player final : public Character {
public:
    explicit Player(Vec spawn);
    void setControls(Controls controls) { controls_ = controls; }
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    void obtain(WeaponSlot slot, int ammo);
    void respawn(Vec checkpoint);
    bool takeDamage(Damage damage) override;
    static constexpr int startingLives = 5;
    int lives() const { return health(); }
    void restoreLives(int count) { heal(count); }
    bool takeFallDamage();
    Ailment ailment() const { return ailment_; }
    float ailmentTime() const { return ailmentTime_; }
    void boost(PowerUp type, float seconds);
    float remaining(PowerUp type) const { return powers_.at(static_cast<std::size_t>(type)); }
    int ammo(WeaponSlot slot) const;
    int pistachios() const { return pistachios_; }
    int keys() const { return keys_; }
    void collectNut() { ++pistachios_; }
    void restorePistachios(int total) { pistachios_ = std::max(0, total); }
    void collectKeys(int count) { keys_ += std::clamp(count, 0, 99 - keys_); }
    bool useKey();
    bool deathFinished() const { return animator_.clip() == "death" && animator_.time() >= .94f; }
    bool unlocked(WeaponSlot slot) const;
    const Weapon& weapon() const;
    WeaponSlot selected() const { return selected_; }
private:
    float immunityDuration() const override { return .86f; }
    void updateMovement(UpdateContext& context);
    bool tryAttack(UpdateContext& context);
    std::array<std::unique_ptr<Weapon>, static_cast<std::size_t>(WeaponSlot::Count)> inventory_;
    WeaponSlot selected_{WeaponSlot::Fists};
    Controls controls_{};
    Animator animator_;
    std::array<float, static_cast<std::size_t>(PowerUp::Count)> powers_{};
    int pistachios_{}, keys_{};
    int facing_{1};
    Pose attackPose_{Pose::Punch};
    float age_{}, jumpGrace_{}, jumpBuffer_{}, swing_{};
    Ailment ailment_{Ailment::None};
    float ailmentTime_{}, ailmentCallout_{};
};
}
