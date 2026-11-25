#include "enemies/Desserts.hpp"
#include "core/UpdateContext.hpp"
#include "systems/CombatSystem.hpp"
#include "ui/Canvas.hpp"
#include <array>
#include <cmath>

namespace pistachio {
namespace {
constexpr Color warning{255, 102, 91, 150};
void tell(Canvas& canvas, Rect body, int facing, float track) {
    const auto c = body.center();
    canvas.text({c.x - 6, body.y - 34}, "!", 25, {255, 201, 100});
    const float start = facing > 0 ? body.right() : body.x - track;
    if (track > 0) {
        canvas.box({start, body.bottom() - 6, track, 6}, warning);
        for (float x = start; x < start + track; x += 32)
            canvas.box({x, body.bottom() - 11, 10, 5}, warning);
    }
}
template<class T> std::unique_ptr<Enemy> makeAt(Vec position) {
    return std::make_unique<T>(position);
}
}
PistachioJar::PistachioJar(Vec p) : Enemy(p, {52, 59}, 38, 100, 13, "jar", {1, 3}, Ailment::Sticky, 1.28f) {}
void PistachioJar::behave(UpdateContext& ctx) {
    const float dx = playerDx(ctx);
    face(direction(dx));
    drive(std::abs(dx) < 440 && (safeAhead(ctx) || !grounded()) ? 137.f : 0.f, ctx.dt);
}
Ashtota::Ashtota(Vec p) : Enemy(p, {55, 50}, 51, 160, 15, "ashtota", {2, 4}, Ailment::Dazed, 1.14f) {}
void Ashtota::behave(UpdateContext& ctx) {
    delay_ -= ctx.dt;
    if (grounded()) {
        face(direction(playerDx(ctx)));
        drive(0, ctx.dt);
        if (delay_ <= 0 && std::abs(playerDx(ctx)) < 550 && safeAhead(ctx)) {
            delay_ = .92f;
            leap(550);
        }
    } else {
        drive(188, ctx.dt);
    }
}
Konafa::Konafa(Vec p) : Enemy(p, {62, 49}, 49, 220, 12, "konafa", {3, 5}, Ailment::Singed, 1.42f) {}
void Konafa::behave(UpdateContext& ctx) {
    const auto dx = playerDx(ctx);
    if (std::abs(dx) > 650) { aiming_ = false; countdown_ = .85f; return; }
    face(direction(dx));
    countdown_ -= ctx.dt;
    aiming_ = countdown_ < .42f;
    if (countdown_ > 0) return;
    const float vertical = std::clamp(playerDy(ctx) * .75f, -210.f, 150.f);
    ctx.combat.launch({bounds().center(), {facing() * 365.f, vertical}, team(),
        withAilment({16, {facing() * 300.f, -175}, 0}), {255, 195, 91}, 2.0f, 13});
    countdown_ = 1.5f;
    showAttack();
    aiming_ = false;
}
void Konafa::drawWarning(Canvas& canvas) const {
    if (aiming_) tell(canvas, bounds(), facing(), 0);
}
Croissant::Croissant(Vec p) : Enemy(p, {73, 55}, 68, 260, 22, "croissant", {2, 4}, Ailment::Unsteady, 1.06f) {}
void Croissant::behave(UpdateContext& ctx) {
    timer_ -= ctx.dt;
    if (action_ == Action::Charge) {
        if (timer_ <= 0 || hitWall() || (grounded() && !safeAhead(ctx))) {
            action_ = Action::Recover;
            timer_ = .66f;
        } else {
            drive(530, ctx.dt);
            return;
        }
    }
    drive(0, ctx.dt);
    if (action_ == Action::Warn && timer_ <= 0) {
        action_ = Action::Charge;
        timer_ = .62f;
        showAttack(timer_);
    } else if (action_ == Action::Recover && timer_ <= 0 && std::abs(playerDx(ctx)) < 510) {
        face(direction(playerDx(ctx)));
        action_ = Action::Warn;
        timer_ = .49f;
    }
}
void Croissant::drawWarning(Canvas& canvas) const {
    if (action_ == Action::Warn) tell(canvas, bounds(), facing(), 230);
}
IceCream::IceCream(Vec p) : Enemy(p, {51, 77}, 61, 300, 12, "icecream", {3, 5}, Ailment::Frozen, 1.75f) {}
void IceCream::behave(UpdateContext& ctx) {
    const float dx = playerDx(ctx);
    face(direction(dx));
    if (std::abs(dx) > 590) return;
    countdown_ -= ctx.dt;
    if (countdown_ > 0) return;
    ctx.combat.launch({bounds().center() + Vec{0, 16}, {facing() * 285.f, -35}, team(),
        withAilment({13, {facing() * 245.f, -145}, 1.75f}), {151, 237, 251}, 2.3f, 17, 45});
    countdown_ = 1.6f;
    showAttack();
}
Damage IceCream::contactDamage(int away) const {
    auto damage = Enemy::contactDamage(away);
    damage.slowSeconds = 1.5f;
    return damage;
}
DubaiChocolate::DubaiChocolate(Vec p) : Enemy(p, {72, 74}, 95, 360, 24, "dubai", {5, 8}, Ailment::Jammed, 1.12f) {}
void DubaiChocolate::behave(UpdateContext& ctx) {
    const float dx = playerDx(ctx);
    face(direction(dx));
    drive(std::abs(dx) < 450 && (safeAhead(ctx) || !grounded()) ? 83.f : 0.f, ctx.dt);
}
int DubaiChocolate::mitigate(int damage) const { return std::max(1, damage - 10); }
KingPistachio::KingPistachio(Vec p) : Enemy(p, {145, 145}, 465, 2500, 26, "king", {25, 40}, Ailment::Heavy, 1.52f) {}
void KingPistachio::volley(CombatPort& combat) const {
    const float speed = enraged() ? 450.f : 340.f;
    for (int i = 0; i < (enraged() ? 5 : 3); ++i) {
        combat.launch({bounds().center() + Vec{facing() * 40.f, 32.f},
            {facing() * (speed + i * 16), -75.f - 115.f * i}, team(),
            withAilment({17, {facing() * 325.f, -205}, 0}), {227, 245, 106}, 2.1f, 17, 470});
    }
    combat.cue(Cue::Attack);
}
void KingPistachio::behave(UpdateContext& ctx) {
    const float dx = playerDx(ctx);
    if (action_ == Action::Rest && std::abs(dx) > 690) { drive(0, ctx.dt); return; }
    timer_ -= ctx.dt;
    if (action_ == Action::Rush) {
        if (timer_ > 0 && !hitWall() && (safeAhead(ctx) || !grounded())) {
            drive(enraged() ? 610.f : 460.f, ctx.dt);
            return;
        }
        action_ = Action::Rest;
        timer_ = enraged() ? .30f : .72f;
        chargingNext_ = false;
    }
    drive(0, ctx.dt);
    if (action_ == Action::Rest && timer_ <= 0) {
        face(direction(dx));
        action_ = Action::Warn;
        timer_ = enraged() ? .38f : .62f;
    } else if (action_ == Action::Warn && timer_ <= 0) {
        if (chargingNext_) {
            action_ = Action::Rush;
            timer_ = enraged() ? .95f : .75f;
            showAttack(timer_);
        } else {
            volley(ctx.combat);
            showAttack(.47f);
            action_ = Action::Rest;
            timer_ = enraged() ? .46f : .93f;
            chargingNext_ = true;
        }
    }
}
void KingPistachio::drawWarning(Canvas& canvas) const {
    if (action_ == Action::Warn) tell(canvas, bounds(), facing(), chargingNext_ ? 365.f : 0.f);
    if (enraged()) {
        const auto b = bounds();
        canvas.box({b.x, b.bottom() - 6, b.w, 10}, {255, 107, 77, 130});
    }
}
std::unique_ptr<Enemy> makeEnemy(std::string_view id, Vec position) {
    using Factory = std::unique_ptr<Enemy>(*)(Vec);
    struct Entry { std::string_view id; Factory create; };
    static constexpr std::array<Entry, 7> entries{{
        {"jar", &makeAt<PistachioJar>}, {"ashtota", &makeAt<Ashtota>},
        {"konafa", &makeAt<Konafa>}, {"croissant", &makeAt<Croissant>},
        {"icecream", &makeAt<IceCream>}, {"dubai", &makeAt<DubaiChocolate>},
        {"king", &makeAt<KingPistachio>}
    }};
    for (const auto& entry : entries) if (entry.id == id) return entry.create(position);
    return {};
}
}
