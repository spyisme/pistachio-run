#include "ui/ParallaxBackground.hpp"
#include "ui/Canvas.hpp"
#include <array>
#include <cmath>

namespace pistachio {
void ParallaxBackground::render(Canvas& c, District district, float camera, float age) const {
    static constexpr std::array<std::string_view, 3> scenes{
        "backgrounds/street", "backgrounds/factory", "backgrounds/palace"
    };
    static constexpr std::array<std::string_view, 3> panoramas{
        "backgrounds/bg1", "backgrounds/bg2", "backgrounds/bg3"
    };
    constexpr float panelWidth = 1320;
    const auto index = static_cast<std::size_t>(district);
    constexpr float panoramaHeight = 756.f, panoramaWidth = panoramaHeight * 3.f;
    const float pan = std::clamp(14.f + camera * .225f, 14.f, panoramaWidth - viewWidth - 14.f);
    if (c.sprite(panoramas[index], {-pan, -14, panoramaWidth, panoramaHeight}, 0, false, false)) {
        c.box({-14, -14, viewWidth + 28, viewHeight + 28}, {21, 16, 32, 79});
        c.box({-14, 610, viewWidth + 28, 125}, {29, 22, 40, 40});
        return;
    }
    const auto whole = static_cast<int>(std::floor(camera * .29f / panelWidth));
    const float offset = camera * .29f - whole * panelWidth;
    const bool mirrored = district != District::Street;
    if (!c.sprite(scenes[index], {-offset, 0, panelWidth, viewHeight}, 0, mirrored && whole % 2 != 0, false)) {
        drawBackdrop(c, district, camera, age);
        return;
    }
    if (offset + viewWidth > panelWidth)
        c.sprite(scenes[index], {panelWidth - offset, 0, panelWidth, viewHeight}, 0, mirrored && whole % 2 == 0, false);
    c.box({0, 0, viewWidth, viewHeight}, {37, 26, 52, 84});
    c.box({0, 618, viewWidth, 102}, {35, 21, 40, 110});
    for (int i = 0; i < 21; ++i) {
        const float x = std::fmod(5000 + i * 211.f - camera * .54f + age * 7, viewWidth);
        const float y = 108 + (i * 97 % 487) + std::sin(age + i) * 8.f;
        c.box({x, y, 3, 3}, {255, 217, 145, static_cast<std::uint8_t>(42 + i % 4 * 8)});
    }
}
}
