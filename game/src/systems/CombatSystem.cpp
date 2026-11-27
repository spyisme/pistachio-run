#include "systems/CombatSystem.hpp"
#include <utility>

namespace pistachio {
void CombatSystem::beginStep(float dt) {
    particles_.update(dt);
}
void CombatSystem::strike(Team source, Rect area, Damage damage, Color color, float radius) {
    hitboxes_.push_back({source, area, damage, color, radius});
}
void CombatSystem::hit(Team source, CombatTarget& target, Damage damage, Color color) {
    if (target.team() == source || !target.takeDamage(damage)) return;
    cue(Cue::Hit);
    if (target.team() == Team::Player && damage.ailment != Ailment::None)
        cue(ailmentInfo(damage.ailment).sound);
    particles_.emitEffect(Effect::Impact, target.combatBounds().center(), color);
}
void CombatSystem::launch(Shot shot) { shots_.push_back(shot); }
void CombatSystem::cue(Cue sound) { cues_.push_back(sound); }
void CombatSystem::effect(Effect fx, Vec center, Color color, float size, int facing) {
    particles_.emitEffect(fx, center, color, size, facing);
}
void CombatSystem::resolve(const std::vector<CombatTarget*>& targets) {
    for (const auto& hitbox : hitboxes_) {
        for (CombatTarget* target : targets) {
            const auto bounds = target->combatBounds();
            if (!bounds.overlaps(hitbox.area)) continue;
            auto damage = hitbox.damage;
            if (hitbox.radius > 0) {
                const auto center = hitbox.area.center();
                const auto dx = std::clamp(center.x, bounds.x, bounds.right()) - center.x;
                const auto dy = std::clamp(center.y, bounds.y, bounds.bottom()) - center.y;
                if (dx * dx + dy * dy > hitbox.radius * hitbox.radius) continue;
                damage.impulse.x = std::abs(damage.impulse.x) *
                    static_cast<float>(direction(bounds.center().x - center.x));
            }
            hit(hitbox.team, *target, damage, hitbox.color);
        }
    }
    hitboxes_.clear();
}
std::vector<Shot> CombatSystem::takeShots() { return std::exchange(shots_, {}); }
std::vector<Cue> CombatSystem::takeCues() { return std::exchange(cues_, {}); }
}
