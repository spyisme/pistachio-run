#include "ui/SpriteRenderer.hpp"
#include "systems/AssetManager.hpp"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <cmath>

namespace pistachio {
namespace {
const AssetManager::Clip* findClip(const AssetManager& assets, std::string_view id, std::string_view pose) {
    if (!pose.empty()) {
        std::string key(id);
        key += '/';
        key += pose;
        if (const auto* clip = assets.find(key)) return clip;
    }
    return assets.find(id);
}
}
bool SpriteRenderer::has(std::string_view id, std::string_view pose) const {
    return findClip(assets_, id, pose) != nullptr;
}
bool SpriteRenderer::draw(sf::RenderTarget& target, std::string_view id, std::string_view pose,
                          Rect area, float seconds, bool flip, bool flash) const {
    const auto* clip = findClip(assets_, id, pose);
    if (!clip || area.w <= 0 || area.h <= 0) return false;
    const auto& frame = clip->animation.frame(seconds);
    sf::Sprite sprite(*clip->texture, sf::IntRect({frame.x, frame.y}, {frame.w, frame.h}));
    sprite.setOrigin({frame.pivot.x, frame.pivot.y});
    sprite.setPosition({std::round(area.center().x), std::round(area.bottom())});
    sprite.setScale({area.w / frame.w * (flip ? -1.f : 1.f), area.h / frame.h});
    if (flash) sprite.setColor(sf::Color(255, 164, 144));
    target.draw(sprite);
    return true;
}
}
