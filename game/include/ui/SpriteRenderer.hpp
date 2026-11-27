#pragma once
#include "core/Types.hpp"

#include <QPainter>

namespace pistachio {
class AssetManager;
class SpriteRenderer {
public:
    explicit SpriteRenderer(const AssetManager& assets) : assets_(assets) {}
    bool draw(QPainter& painter, std::string_view id, std::string_view pose,
              Rect area, float seconds, bool flip, bool flash) const;
private:
    const AssetManager& assets_;
};
}
