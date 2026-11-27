#include "systems/ParticleSystem.hpp"
#include "ui/Canvas.hpp"
#include <cmath>

namespace pistachio {
namespace {
struct Profile { int pieces; float lifetime; float speed; std::string_view art; };
constexpr Profile profiles[]{
    {4, .16f, 102.f, ""}, {5, .16f, 130.f, "effects/slash"},
    {6, .115f, 166.f, "effects/gun"}, {8, .31f, 162.f, ""},
    {27, .42f, 330.f, "effects/bomb"}, {7, .38f, 122.f, ""},
    {12, .39f, 208.f, ""}
};
const Profile& profile(Effect effect) { return profiles[static_cast<std::size_t>(effect)]; }
}
void ParticleSystem::emitEffect(Effect effect, Vec center, Color color, float size, int facing) {
    const auto& spec = profile(effect);
    if (flashes_.size() < 80 && (effect == Effect::Slash || effect == Effect::Muzzle || effect == Effect::Chocolate))
        flashes_.push_back({effect, center, color, spec.lifetime, spec.lifetime, size, facing});
    for (int i = 0; i < spec.pieces && particles_.size() < 1024; ++i) {
        const float angle = (nextPattern_++ % 197) * 2.399963f;
        const float velocity = spec.speed * (.45f + .55f * (i % 7) / 6);
        const auto shade = effect == Effect::Chocolate && i % 3 == 1 ? Color{92, 47, 36} : color;
        particles_.push_back({center, {std::cos(angle) * velocity, std::sin(angle) * velocity - 32.f},
                              shade, spec.lifetime, spec.lifetime, 2.5f + static_cast<float>(i % 5)});
    }
}
void ParticleSystem::score(Vec position, int points, Color color) {
    if (points > 0 && captions_.size() < 96) captions_.push_back({position, points, color, .74f});
}
void ParticleSystem::update(float dt) {
    for (auto& particle : particles_) {
        particle.time -= dt;
        particle.position = particle.position + particle.velocity * dt;
        particle.velocity.y += 465 * dt;
    }
    for (auto& flash : flashes_) flash.time -= dt;
    for (auto& caption : captions_) {
        caption.time -= dt;
        caption.position.y -= 53 * dt;
    }
    const auto expired = [](const auto& element) { return element.time <= 0; };
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), expired), particles_.end());
    flashes_.erase(std::remove_if(flashes_.begin(), flashes_.end(), expired), flashes_.end());
    captions_.erase(std::remove_if(captions_.begin(), captions_.end(), expired), captions_.end());
}
void ParticleSystem::render(Canvas& c) const {
    for (const auto& flash : flashes_) {
        const float t = flash.duration - flash.time;
        const float s = flash.size * (.65f + .35f * t / flash.duration);
        const Rect area{flash.center.x - s, flash.center.y - s * .74f, s * 2, s * 1.48f};
        if (c.sprite(profile(flash.effect).art, area, t, flash.facing < 0, false)) continue;
        auto color = flash.color;
        color.a = static_cast<std::uint8_t>(std::max(0.f, flash.time / flash.duration) * 115);
        if (flash.effect == Effect::Slash) {
            const auto p = flash.center;
            const float edge = flash.facing * s;
            c.polygon({{p.x - edge * .5f, p.y - s * .6f}, {p.x + edge * .6f, p.y - s * .48f},
                       {p.x + edge, p.y}, {p.x + edge * .6f, p.y + s * .48f},
                       {p.x - edge * .5f, p.y + s * .6f}, {p.x + edge * .44f, p.y}}, color);
        } else {
            c.disc(flash.center, s, color);
        }
    }
    for (const auto& p : particles_) {
        auto color = p.color;
        color.a = static_cast<std::uint8_t>(p.time / p.duration * 230);
        c.box({p.position.x, p.position.y, p.size, p.size}, color);
    }
    for (const auto& caption : captions_) {
        const std::string points = "+" + std::to_string(caption.points);
        const float x = caption.position.x - points.size() * 6.f;
        auto color = caption.color;
        color.a = static_cast<std::uint8_t>(std::min(1.f, caption.time * 4) * 255);
        c.text({x + 2, caption.position.y + 2}, points, 17, {32, 25, 40, color.a});
        c.text({x, caption.position.y}, points, 17, color);
    }
}
}
