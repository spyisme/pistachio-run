#include "entities/Projectile.hpp"
#include "core/UpdateContext.hpp"
#include "entities/Character.hpp"
#include "systems/PhysicsSystem.hpp"
#include "ui/Canvas.hpp"
#include <limits>

namespace pistachio {
namespace {
float contactTime(Rect from, Vec travel, Rect obstacle) {
    float first = 0, last = 1;
    const auto axis = [&](float origin, float step, float low, float high) {
        if (step == 0) return origin > low && origin < high;
        float enter = (low - origin) / step;
        float leave = (high - origin) / step;
        if (enter > leave) std::swap(enter, leave);
        first = std::max(first, enter);
        last = std::min(last, leave);
        return first <= last;
    };
    if (!axis(from.x, travel.x, obstacle.x - from.w, obstacle.right()) ||
        !axis(from.y, travel.y, obstacle.y - from.h, obstacle.bottom()))
        return std::numeric_limits<float>::infinity();
    return first;
}
}
Projectile::Projectile(Shot shot)
    : GameObject(shot.position - Vec{shot.size / 2, shot.size / 2}, {shot.size, shot.size}), shot_(shot) {}
void Projectile::update(UpdateContext& ctx) {
    traveled_ = bounds();
    shot_.velocity.y += shot_.gravity * ctx.dt;
    const auto motion = ctx.physics.move(bounds(), shot_.velocity, ctx.dt, ctx.platforms, ctx.ledges);
    setPosition(motion.position);
    hitWall_ = motion.wall || motion.velocity.y != shot_.velocity.y;
    shot_.life -= ctx.dt;
}
void Projectile::impact(CombatPort& combat) {
    const auto center = bounds().center();
    combat.strike(shot_.team, {center.x - shot_.blast, center.y - shot_.blast,
                  shot_.blast * 2, shot_.blast * 2}, shot_.damage, shot_.color, shot_.blast);
    if (shot_.style == ShotStyle::Nutella) {
        combat.effect(Effect::Chocolate, center, {166, 92, 55}, shot_.blast * .64f);
        combat.cue(Cue::Explosion);
    }
}
void Projectile::collide(const std::vector<CombatTarget*>& targets, CombatPort& combat) {
    CombatTarget* hit = nullptr;
    float nearest = 2;
    const Vec travel = position() - Vec{traveled_.x, traveled_.y};
    for (auto* target : targets) {
        if (target->team() == shot_.team || !target->alive()) continue;
        const float time = contactTime(traveled_, travel, target->combatBounds());
        if (time < nearest) { hit = target; nearest = time; }
    }
    if (hit) {
        setPosition(Vec{traveled_.x, traveled_.y} + travel * nearest);
        if (shot_.blast == 0) combat.hit(shot_.team, *hit, shot_.damage, shot_.color);
    }
    expired_ = hit || hitWall_ || shot_.life <= 0 || position().y > 920;
    if (expired_ && shot_.blast > 0) impact(combat);
    if (hitWall_ && !hit && shot_.style == ShotStyle::Caramel)
        combat.effect(Effect::Impact, bounds().center(), shot_.color);
}
void Projectile::render(Canvas& canvas) const {
    const auto b = bounds();
    const auto c = b.center();
    const auto tail = static_cast<float>(direction(shot_.velocity.x));
    if (shot_.style == ShotStyle::Nutella &&
        canvas.sprite("items/bomb", {c.x - 17, c.y - 19, 34, 38}, 0, false, false)) return;
    if (shot_.style == ShotStyle::Caramel) {
        for (int i = 1; i <= 5; ++i)
            canvas.box({c.x - tail * i * 8 - 3, c.y - 2, 6.f, 4.f},
                       {197, 101, 45, static_cast<std::uint8_t>(230 - i * 37)});
        canvas.disc(c, b.w * .67f, {215, 124, 51});
        canvas.disc({c.x + tail * 3, c.y - 2}, b.w * .33f, {255, 221, 151});
        return;
    }
    canvas.disc({c.x - 13 * tail, c.y}, b.w * .40f, {shot_.color.r, shot_.color.g, shot_.color.b, 120});
    canvas.disc(c, b.w * .71f, shot_.color);
    canvas.disc({c.x - 2, c.y - 2}, b.w * .22f, {255, 247, 194});
}
}
