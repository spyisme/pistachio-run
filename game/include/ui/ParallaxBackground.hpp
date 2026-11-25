#pragma once
#include "ui/Art.hpp"

namespace pistachio {
class ParallaxBackground {
public:
    void render(Canvas& canvas, District district, float camera, float age) const;
};
}
