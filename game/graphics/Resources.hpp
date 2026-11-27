#pragma once
#include "graphics/Canvas.hpp"
#include "graphics/Assets.hpp"
#include "graphics/SpriteRenderer.hpp"
#include <QRawFont>
#include <QTemporaryDir>
#include <array>
#include <filesystem>
#include <map>
#include <memory>

QT_BEGIN_NAMESPACE
class QSoundEffect;
QT_END_NAMESPACE

namespace pistachio {
class Resources {
public:
    Resources();
    ~Resources();
    void load(const std::filesystem::path& assets);
    const Assets& artwork() const { return artwork_; }
    const QRawFont& font(unsigned size) const;
    void play(Cue cue);
private:
    Assets artwork_;
    QRawFont font_;
    mutable std::map<unsigned, QRawFont> fontSizes_;
    QTemporaryDir fallbackAudio_;
    static constexpr auto cueCount = static_cast<std::size_t>(Cue::Count);
    std::array<std::unique_ptr<QSoundEffect>, cueCount> sounds_;
};

class RenderSurface final : public SceneCanvas {
public:
    RenderSurface(QPainter& painter, QSize size, const Resources& resources);
    void screen() override;
    void world(float left) override;
    void shake(Vec offset) override { shake_ = offset; }
    static Vec logical(QSize size, QPointF pixel);
    void box(Rect area, Color color) override;
    void disc(Vec center, float radius, Color color) override;
    void polygon(std::initializer_list<Vec> points, Color color) override;
    void text(Vec position, std::string_view words, unsigned size, Color color) override;
    bool sprite(std::string_view id, Rect area, float time, bool flip, bool flash) override;
    bool animatedSprite(std::string_view id, std::string_view pose, Rect area,
                        float time, bool flip, bool flash) override;
private:
    QPainter& painter_;
    const Resources& resources_;
    SpriteRenderer sprites_;
    QRectF viewport_;
    Vec shake_{};
};
}
