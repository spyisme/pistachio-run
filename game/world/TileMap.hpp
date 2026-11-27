#pragma once
#include "graphics/Art.hpp"
#include <vector>

namespace pistachio {
class TileMap {
public:
    void addSolid(Rect area) { solids_.push_back(area); }
    void addLedge(Rect area) { ledges_.push_back(area); }
    void addHazard(Rect area) { hazards_.push_back(area); }
    const std::vector<Rect>& solids() const { return solids_; }
    const std::vector<Rect>& ledges() const { return ledges_; }
    const std::vector<Rect>& hazards() const { return hazards_; }
    void render(Canvas& canvas, District district, Rect visible, float width) const;
private:
    std::vector<Rect> solids_, ledges_, hazards_;
};
}
