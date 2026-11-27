#include "systems/AssetManager.hpp"
#include <QFileInfo>
#include <QImage>
#include <array>
#include <cmath>
#include <fstream>
#include <utility>

namespace pistachio {
AssetManager::Texture::Texture(QPixmap pixels) : pixels_(std::move(pixels)) {}

const QPixmap& AssetManager::Texture::pixels(bool flash) const {
    if (!flash) return pixels_;
    if (flash_.isNull()) {
        auto tinted = pixels_.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < tinted.height(); ++y) {
            auto* row = reinterpret_cast<QRgb*>(tinted.scanLine(y));
            for (int x = 0; x < tinted.width(); ++x) {
                const auto pixel = row[x];
                row[x] = qRgba(qRed(pixel), qGreen(pixel) * 164 / 255,
                               qBlue(pixel) * 144 / 255, qAlpha(pixel));
            }
        }
        flash_ = QPixmap::fromImage(std::move(tinted));
        flash_.setDevicePixelRatio(1);
    }
    return flash_;
}

std::shared_ptr<const AssetManager::Texture> AssetManager::texture(const std::filesystem::path& file) {
    const auto cached = textures_.find(file);
    if (cached != textures_.end()) return cached->second;
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error)) return {};
    QPixmap image(QFileInfo(file).filePath());
    if (image.isNull()) return {};
    image.setDevicePixelRatio(1);
    return textures_.emplace(file, std::make_shared<Texture>(std::move(image))).first->second;
}
void AssetManager::load(const std::filesystem::path& assets) {
    const auto processed = assets / "processed";
    std::ifstream index(processed / "atlas.txt");
    std::string marker;
    int version{};
    if (index >> marker >> version; marker == "pistachio-atlas" && version == 1) {
        std::string id, filename;
        int loop{}, count{};
        float fps{};
        while (index >> id >> filename >> fps >> loop >> count) {
            if (count < 1 || count > 200) break;
            std::vector<AnimationFrame> frames(static_cast<std::size_t>(count));
            for (auto& f : frames) index >> f.x >> f.y >> f.w >> f.h >> f.pivot.x >> f.pivot.y;
            if (!index) break;
            const std::filesystem::path relative(filename);
            if (relative.has_root_path() || filename.find("..") != std::string::npos ||
                relative.extension() != ".png" || !std::isfinite(fps) || fps <= 0 || fps > 120) continue;
            auto image = texture(processed / relative);
            if (!image) continue;
            const auto size = image->size();
            const auto valid = [size](const AnimationFrame& f) {
                return f.x >= 0 && f.y >= 0 && f.w > 0 && f.h > 0 &&
                    static_cast<std::int64_t>(f.x) + f.w <= size.width() &&
                    static_cast<std::int64_t>(f.y) + f.h <= size.height() &&
                    f.pivot.x >= 0 && f.pivot.x <= f.w && f.pivot.y >= 0 && f.pivot.y <= f.h;
            };
            if (std::all_of(frames.begin(), frames.end(), valid))
                clips_.try_emplace(id, Clip{std::move(image), Animation(std::move(frames), fps, loop != 0)});
        }
    }
    static constexpr std::array ids{"player", "jar", "ashtota", "konafa", "croissant", "icecream", "dubai", "king"};
    for (const auto* id : ids) {
        auto image = texture(assets / "sprites" / (std::string(id) + ".png"));
        if (!image) continue;
        const auto size = image->size();
        if (size.height() == 0 || size.width() % size.height() != 0) continue;
        const auto cell = size.height();
        std::vector<AnimationFrame> frames;
        for (int x = 0; x < size.width(); x += cell)
            frames.push_back({x, 0, cell, cell, {cell / 2.f, static_cast<float>(cell)}});
        clips_.try_emplace(id, Clip{std::move(image), Animation(std::move(frames), 9.f, true)});
    }
    for (int zone = 1; zone <= 3; ++zone) {
        const auto name = "bg" + std::to_string(zone);
        auto image = texture(assets / "panoramas" / (name + ".png"));
        if (!image) continue;
        const auto size = image->size();
        const AnimationFrame frame{0, 0, size.width(), size.height(),
                                   {size.width() / 2.f, static_cast<float>(size.height())}};
        clips_.try_emplace("backgrounds/" + name, Clip{std::move(image), Animation({frame}, 1.f, true)});
    }
}
const AssetManager::Clip* AssetManager::find(std::string_view id) const {
    const auto found = clips_.find(id);
    return found == clips_.end() ? nullptr : &found->second;
}
}
