#pragma once
#include "core/Types.hpp"
#include "systems/CombatTarget.hpp"
#include "systems/ParticleSystem.hpp"
#include <vector>

namespace pistachio {
enum class ShotStyle { Dessert, Caramel, Nutella };
struct Shot {
    Vec position, velocity;
    Team team{};
    Damage damage;
    Color color{255, 200, 90};
    float life{1.5f}, size{10}, gravity{}, blast{};
    ShotStyle style{ShotStyle::Dessert};
};
class CombatPort {
public:
    virtual ~CombatPort() = default;
    virtual void strike(Team source, Rect area, Damage damage, Color color, float radius = 0) = 0;
    virtual void hit(Team source, CombatTarget& target, Damage damage, Color color) = 0;
    virtual void launch(Shot shot) = 0;
    virtual void cue(Cue sound) = 0;
    virtual void effect(Effect effect, Vec center, Color color, float size = 30, int facing = 1) = 0;
};
class CombatSystem final : public CombatPort {
public:
    void beginStep(float dt);
    void strike(Team source, Rect area, Damage damage, Color color, float radius = 0) override;
    void hit(Team source, CombatTarget& target, Damage damage, Color color) override;
    void launch(Shot shot) override;
    void cue(Cue sound) override;
    void effect(Effect effect, Vec center, Color color, float size = 30, int facing = 1) override;
    void resolve(const std::vector<CombatTarget*>& targets);
    std::vector<Shot> takeShots();
    std::vector<Cue> takeCues();
    ParticleSystem& particles() { return particles_; }
    const ParticleSystem& particles() const { return particles_; }
private:
    struct Hitbox { Team team; Rect area; Damage damage; Color color; float radius; };
    std::vector<Hitbox> hitboxes_;
    std::vector<Shot> shots_;
    std::vector<Cue> cues_;
    ParticleSystem particles_;
};
}
