#include "ui/SpriteRenderer.hpp"
#include "systems/AssetManager.hpp"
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
bool SpriteRenderer::draw(QPainter& painter, std::string_view id, std::string_view pose,
                          Rect area, float seconds, bool flip, bool flash) const {
    const auto* clip = findClip(assets_, id, pose);
    if (!clip || area.w <= 0 || area.h <= 0) return false;
    const auto& frame = clip->animation.frame(seconds);
    painter.save();
    painter.translate(std::round(area.center().x), std::round(area.bottom()));
    painter.scale(flip ? -area.w / frame.w : area.w / frame.w, area.h / frame.h);
    painter.drawPixmap(QRectF(-frame.pivot.x, -frame.pivot.y, frame.w, frame.h),
                       clip->texture->pixels(flash), QRectF(frame.x, frame.y, frame.w, frame.h));
    painter.restore();
    return true;
}
}
