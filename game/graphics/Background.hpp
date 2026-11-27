#pragma once
#include "graphics/Art.hpp"

namespace pistachio {
class Background {
public:
    void render(Canvas& canvas, District district, float camera, float age) const;
};
}
