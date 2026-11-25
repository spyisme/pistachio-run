#include "entities/BreakableCrate.hpp"
#include "core/UpdateContext.hpp"
#include "entities/Player.hpp"
#include "ui/Canvas.hpp"
#include <utility>

namespace pistachio {
BreakableCrate::BreakableCrate(Vec position, std::string loot, int amount, bool locked)
    : GameObject(position, {46, 46}), loot_(std::move(loot)), amount_(amount), locked_(locked) {}
void BreakableCrate::update(UpdateContext& ctx) {
    const auto b = bounds();
    if (alive() && locked_ && ctx.player.alive() && Rect{b.x - 14, b.y - 12, b.w + 28, b.h + 12}.overlaps(ctx.player.bounds()) &&
        ctx.player.useKey()) {
        durability_ = 0;
    }
}
bool BreakableCrate::takeDamage(Damage damage) {
    if (!alive() || locked_ || damage.points <= 0) return false;
    durability_ = std::max(0, durability_ - damage.points);
    return true;
}
void BreakableCrate::render(Canvas& c) const {
    const auto b = bounds();
    if (!c.sprite(locked_ ? "tiles/mystery" : "tiles/crate", b, 0, false, false)) {
        c.box(b, {113, 58, 43});
        c.box({b.x + 4, b.y + 4, b.w - 8, b.h - 8}, {201, 131, 71});
        c.polygon({{b.x + 5, b.y + 5}, {b.x + 11, b.y + 5}, {b.right() - 4, b.bottom() - 5},
                    {b.right() - 10, b.bottom() - 5}}, {113, 58, 43});
    }
    if (locked_) c.text({b.x + 4, b.y - 13}, "KEY", 12, {255, 222, 119});
}
}
