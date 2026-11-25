#include "enemies/Enemy.hpp"
#include "core/UpdateContext.hpp"
#include "entities/Player.hpp"
#include "systems/CombatSystem.hpp"
#include "ui/Art.hpp"
#include "ui/Canvas.hpp"

namespace pistachio {
Enemy::Enemy(Vec p, Vec size, int health, int points, int contact, std::string_view art, LootTable loot,
             Ailment ailment, float effectSeconds)
    : Character(p, size, health, Team::Dessert), points_(points), contact_(contact), art_(art), loot_(loot),
      ailment_(ailment), effectSeconds_(effectSeconds) {}
bool Enemy::startDeath() {
    if (deathStarted_) return false;
    deathStarted_ = true;
    animator_.advance(Pose::Death, 0);
    return true;
}
float Enemy::playerDx(const UpdateContext& ctx) const {
    return ctx.player.bounds().center().x - bounds().center().x;
}
float Enemy::playerDy(const UpdateContext& ctx) const {
    return ctx.player.bounds().center().y - bounds().center().y;
}
bool Enemy::safeAhead(const UpdateContext& ctx) const {
    const auto b = bounds();
    const Rect foot{facing_ > 0 ? b.right() + 6 : b.x - 9, b.bottom(), 3, 19};
    const auto supports = [foot](Rect surface) { return surface.overlaps(foot); };
    return std::any_of(ctx.platforms.begin(), ctx.platforms.end(), supports) ||
           (ctx.ledges && std::any_of(ctx.ledges->begin(), ctx.ledges->end(), supports));
}
void Enemy::drive(float speed, float dt) { steer(speed * facing_, 1940, dt); }
Damage Enemy::contactDamage(int away) const {
    return withAilment({contact_, {away * 365.f, -260}, 0});
}
Damage Enemy::withAilment(Damage damage) const {
    damage.ailment = ailment_;
    damage.ailmentSeconds = effectSeconds_;
    return damage;
}
void Enemy::update(UpdateContext& ctx) {
    if (deathStarted_ || !alive()) {
        animator_.advance(Pose::Death, ctx.dt);
        return;
    }
    advanceTimers(ctx.dt);
    age_ += ctx.dt;
    contactTimer_ = std::max(0.f, contactTimer_ - ctx.dt);
    attackTime_ = std::max(0.f, attackTime_ - ctx.dt);
    behave(ctx);
    move(ctx);
    if (contactTimer_ == 0 && bounds().overlaps(ctx.player.bounds())) {
        ctx.combat.strike(team(), bounds(), contactDamage(direction(playerDx(ctx))), {255, 114, 105});
        contactTimer_ = .28f;
        showAttack();
    }
    const Pose motion = !grounded() ? Pose::Jump : std::abs(velocity().x) > 20 ? Pose::Run : Pose::Idle;
    animator_.advance(hurting() ? Pose::Hurt : attackTime_ > 0 ? Pose::Attack : motion, ctx.dt);
}
void Enemy::render(Canvas& canvas) const {
    if (!deathStarted_) drawWarning(canvas);
    drawDessert(canvas, art_, bounds(), age_, facing_, alive() && invulnerable(), animator_.clip(), animator_.time());
    if (alive() && health() < maxHealth() && !isBoss()) {
        const auto b = bounds();
        canvas.box({b.x, b.y - 10, b.w, 5}, {37, 30, 48});
        canvas.box({b.x, b.y - 10, b.w * health() / maxHealth(), 5}, {204, 232, 107});
    }
}
}
