#pragma once
#include "graphics/Animation.hpp"
#include <QPixmap>
#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace pistachio {
class Assets {
public:
    class Texture {
    public:
        explicit Texture(QPixmap pixels);
        QSize size() const { return pixels_.size(); }
        const QPixmap& pixels(bool flash) const;
    private:
        QPixmap pixels_;
        mutable QPixmap flash_;
    };

    struct Clip {
        std::shared_ptr<const Texture> texture;
        Animation animation;
    };
    void load(const std::filesystem::path& assets);
    const Clip* find(std::string_view id) const;
private:
    std::shared_ptr<const Texture> texture(const std::filesystem::path& file);
    std::map<std::filesystem::path, std::shared_ptr<const Texture>> textures_;
    std::map<std::string, Clip, std::less<>> clips_;
};
}
