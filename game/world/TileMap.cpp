#include "world/TileMap.hpp"
#include "graphics/Canvas.hpp"
#include <array>
#include <cmath>

namespace pistachio {
namespace {
void tileRow(Canvas& c, std::string_view id, Rect area, float cellWidth, Rect visible) {
    const float clipped = std::max(area.x, visible.x);
    for (float x = area.x + std::floor((clipped - area.x) / cellWidth) * cellWidth;
         x < area.right() && x < visible.right(); x += cellWidth) {
        const float remaining = area.right() - x;
        c.sprite(id, {x, area.y, std::min(remaining, cellWidth), area.h}, 0, false, false);
    }
}
}
void TileMap::render(Canvas& c, District district, Rect visible, float worldWidth) const {
    static constexpr std::array<std::string_view, 3> top{"tiles/ledge", "tiles/beam", "tiles/honey"};
    static constexpr std::array<std::string_view, 3> fill{"tiles/sand", "tiles/stone", "tiles/brick"};
    const auto index = static_cast<std::size_t>(district);
    const auto draw = [&](Rect area) {
        if (!area.overlaps(visible) || area.x < 0 || area.x >= worldWidth) return;
        drawPlatform(c, area, district, false);
        const float topHeight = std::min(area.h, 37.f);
        for (float row = area.y + topHeight; row < area.bottom(); row += 57)
            tileRow(c, fill[index], {area.x, row, area.w, std::min(57.f, area.bottom() - row)}, 57, visible);
        tileRow(c, top[index], {area.x, area.y, area.w, topHeight},
                district == District::Street ? 141.f : 88.f, visible);
    };
    for (const auto area : solids_) draw(area);
    for (const auto area : ledges_) draw(area);
    for (const auto area : hazards_) {
        if (!area.overlaps(visible)) continue;
        if (!c.sprite("tiles/spikes", area, 0, false, false)) drawPlatform(c, area, district, true);
    }
}
}
