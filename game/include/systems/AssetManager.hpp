#pragma once
#include "ui/Animation.hpp"
#include <SFML/Graphics/Texture.hpp>
#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace pistachio {
class AssetManager {
public:
    struct Clip {
        std::shared_ptr<const sf::Texture> texture;
        Animation animation;
    };
    void load(const std::filesystem::path& assets);
    const Clip* find(std::string_view id) const;
private:
    std::shared_ptr<const sf::Texture> texture(const std::filesystem::path& file);
    std::map<std::filesystem::path, std::shared_ptr<const sf::Texture>> textures_;
    std::map<std::string, Clip, std::less<>> clips_;
};
}
