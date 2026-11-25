#pragma once
#include "ui/Canvas.hpp"
#include "systems/AssetManager.hpp"
#include "ui/SpriteRenderer.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace pistachio {
class ResourceManager {
public:
    void load(const std::filesystem::path& assets);
    const AssetManager& artwork() const { return artwork_; }
    const sf::Font* font() const { return font_.get(); }
    void play(Cue cue);
private:
    AssetManager artwork_;
    std::unique_ptr<sf::Font> font_;
    static constexpr auto cueCount = static_cast<std::size_t>(Cue::Count);
    std::array<std::unique_ptr<sf::SoundBuffer>, cueCount> buffers_;
    std::array<std::unique_ptr<sf::Sound>, cueCount> sounds_;
};

class RenderSurface final : public SceneCanvas {
public:
    RenderSurface(sf::RenderWindow& window, const ResourceManager& resources);
    void resize(sf::Vector2u size);
    void screen() override;
    void world(float left) override;
    void shake(Vec offset) override { shake_ = offset; }
    Vec logical(sf::Vector2i pixel) const;
    void flush();
    void box(Rect area, Color color) override;
    void disc(Vec center, float radius, Color color) override;
    void polygon(std::initializer_list<Vec> points, Color color) override;
    void text(Vec position, std::string_view words, unsigned size, Color color) override;
    bool sprite(std::string_view id, Rect area, float time, bool flip, bool flash) override;
    bool animatedSprite(std::string_view id, std::string_view pose, Rect area,
                        float time, bool flip, bool flash) override;
private:
    void triangle(Vec a, Vec b, Vec c, Color color);
    sf::RenderWindow& window_;
    const ResourceManager& resources_;
    SpriteRenderer sprites_;
    sf::View screen_;
    Vec shake_{};
    std::vector<sf::Vertex> vertices_;
};
}
