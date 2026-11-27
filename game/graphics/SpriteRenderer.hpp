#pragma once
#include "world/Types.hpp"

#include <QPainter>

namespace pistachio {
class Assets;
class SpriteRenderer {
public:
    explicit SpriteRenderer(const Assets& assets) : assets_(assets) {}
    bool draw(QPainter& painter, std::string_view id, std::string_view pose,
              Rect area, float seconds, bool flip, bool flash) const;
private:
    const Assets& assets_;
};
}
