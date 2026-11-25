#pragma once
#include "core/Types.hpp"

namespace sf { class RenderTarget; }
namespace pistachio {
class AssetManager;
class SpriteRenderer {
public:
    explicit SpriteRenderer(const AssetManager& assets) : assets_(assets) {}
    bool draw(sf::RenderTarget& target, std::string_view id, std::string_view pose,
              Rect area, float seconds, bool flip, bool flash) const;
    bool has(std::string_view id, std::string_view pose = {}) const;
private:
    const AssetManager& assets_;
};
}
