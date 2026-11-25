#include "entities/Pickup.hpp"
#include "core/UpdateContext.hpp"
#include "entities/Player.hpp"
#include "systems/CombatSystem.hpp"
#include "systems/PhysicsSystem.hpp"
#include "ui/Canvas.hpp"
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
}
