#include "systems/ResourceManager.hpp"
#include <cmath>

namespace pistachio {
namespace {
sf::Color sfColor(Color color) { return {color.r, color.g, color.b, color.a}; }
sf::Vector2f sfPoint(Vec p) { return {p.x, p.y}; }
bool available(const std::filesystem::path& file) {
    std::error_code error;
    return std::filesystem::is_regular_file(file, error);
}
using Glyph = std::array<unsigned char, 7>;
constexpr std::array<Glyph, 26> letters{{
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
}};
constexpr std::array<Glyph, 10> digits{{
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
}};
Glyph glyph(char letter) {
    if (letter >= 'a' && letter <= 'z') letter = static_cast<char>(letter - 'a' + 'A');
    if (letter >= 'A' && letter <= 'Z') return letters[letter - 'A'];
    if (letter >= '0' && letter <= '9') return digits[letter - '0'];
    switch (letter) {
        case '>': return {16,8,4,2,4,8,16};
        case '<': return {1,2,4,8,4,2,1};
        case '+': return {0,4,4,31,4,4,0};
        case '-': return {0,0,0,31,0,0,0};
        case '!': return {4,4,4,4,4,0,4};
        case '/': return {1,1,2,4,8,16,16};
        case ':': return {0,4,4,0,4,4,0};
        case '.': return {0,0,0,0,0,4,4};
        case ',': return {0,0,0,0,4,4,8};
        case '\'': return {4,4,8,0,0,0,0};
        default: return {};
    }
}
}
void ResourceManager::load(const std::filesystem::path& assets) {
    artwork_.load(assets);
    const auto fontPath = assets / "fonts" / "ui.ttf";
    if (available(fontPath)) {
        auto font = std::make_unique<sf::Font>();
        if (font->openFromFile(fontPath)) font_ = std::move(font);
    }
    static constexpr std::array names{"jump", "attack", "hit", "pickup", "checkpoint", "clear", "explosion",
                                     "defeat", "fall", "sticky", "dazed", "singed", "unsteady", "freeze", "jammed", "heavy"};
    static constexpr std::array pitches{380.f, 220.f, 115.f, 630.f, 530.f, 750.f, 64.f,
                                        415.f, 185.f, 295.f, 440.f, 247.f, 147.f, 960.f, 123.f, 90.f};
    static_assert(names.size() == cueCount && pitches.size() == cueCount);
    for (std::size_t i = 0; i < names.size(); ++i) {
        auto buffer = std::make_unique<sf::SoundBuffer>();
        const auto path = assets / "audio" / (std::string(names[i]) + ".wav");
        bool loaded = available(path) && buffer->loadFromFile(path);
        if (!loaded) {
            constexpr unsigned sampleRate = 22050;
            const auto cue = static_cast<Cue>(i);
            const bool defeat = cue == Cue::Defeat;
            const bool fall = cue == Cue::Fall;
            const bool freeze = cue == Cue::Freeze;
            std::vector<std::int16_t> samples(defeat || freeze || fall ? 6600u : i >= 3 ? 3600u : 2000u);
            for (std::size_t s = 0; s < samples.size(); ++s) {
                const auto t = static_cast<float>(s) / sampleRate;
                const auto decay = 1.f - static_cast<float>(s) / samples.size();
                const auto glide = fall ? -2.6f : defeat ? -1.4f : i >= 3 ? 2.f : -2.f;
                const auto phase = 6.2831853f * t * pitches[i] * (1.f + glide * t);
                const auto overtone = freeze ? std::sin(phase * 1.73f) * .31f :
                                              defeat ? std::sin(phase * 1.5f) * .32f : 0.f;
                const auto wave = std::sin(phase) + overtone;
                samples[s] = static_cast<std::int16_t>(8000 * decay * decay * wave);
            }
            loaded = buffer->loadFromSamples(samples.data(), samples.size(), 1, sampleRate, {sf::SoundChannel::Mono});
        }
        if (loaded) {
            sounds_[i] = std::make_unique<sf::Sound>(*buffer);
            sounds_[i]->setVolume(32.f);
            buffers_[i] = std::move(buffer);
        }
    }
}
void ResourceManager::play(Cue cue) {
    const auto& sound = sounds_.at(static_cast<std::size_t>(cue));
    if (sound) sound->play();
}
RenderSurface::RenderSurface(sf::RenderWindow& window, const ResourceManager& resources)
    : window_(window), resources_(resources), sprites_(resources.artwork()), screen_(sf::FloatRect({0, 0}, {viewWidth, viewHeight})) {
    vertices_.reserve(20000);
    resize(window.getSize());
}
void RenderSurface::resize(sf::Vector2u size) {
    if (size.x == 0 || size.y == 0) return;
    const auto ratio = static_cast<float>(size.x) / size.y;
    const auto logicalRatio = viewWidth / viewHeight;
    const auto width = std::min(1.f, logicalRatio / ratio);
    const auto height = std::min(1.f, ratio / logicalRatio);
    screen_.setViewport(sf::FloatRect({(1.f - width) / 2, (1.f - height) / 2}, {width, height}));
    screen();
}
void RenderSurface::screen() {
    flush();
    auto view = screen_;
    view.setCenter({viewWidth / 2 - shake_.x, viewHeight / 2 - shake_.y});
    window_.setView(view);
}
void RenderSurface::world(float left) {
    flush();
    auto view = screen_;
    view.setCenter({left + viewWidth / 2 - shake_.x, viewHeight / 2 - shake_.y});
    window_.setView(view);
}
Vec RenderSurface::logical(sf::Vector2i pixel) const {
    const auto point = window_.mapPixelToCoords(pixel, screen_);
    return {point.x, point.y};
}
void RenderSurface::flush() {
    if (vertices_.empty()) return;
    window_.draw(vertices_.data(), vertices_.size(), sf::PrimitiveType::Triangles);
    vertices_.clear();
}
void RenderSurface::triangle(Vec a, Vec b, Vec c, Color color) {
    const auto rgb = sfColor(color);
    vertices_.push_back({sfPoint(a), rgb, {}});
    vertices_.push_back({sfPoint(b), rgb, {}});
    vertices_.push_back({sfPoint(c), rgb, {}});
}
void RenderSurface::box(Rect area, Color color) {
    if (area.w <= 0 || area.h <= 0) return;
    const Vec a{area.x, area.y}, b{area.right(), area.y};
    const Vec c{area.right(), area.bottom()}, d{area.x, area.bottom()};
    triangle(a, b, c, color);
    triangle(a, c, d, color);
}
void RenderSurface::disc(Vec center, float radius, Color color) {
    constexpr int sides = 20;
    auto previous = center + Vec{radius, 0};
    for (int i = 1; i <= sides; ++i) {
        const auto angle = i * (6.2831853f / sides);
        const auto next = center + Vec{std::cos(angle) * radius, std::sin(angle) * radius};
        triangle(center, previous, next, color);
        previous = next;
    }
}
void RenderSurface::polygon(std::initializer_list<Vec> points, Color color) {
    if (points.size() < 3) return;
    const auto first = points.begin();
    for (auto point = first + 1; point + 1 != points.end(); ++point)
        triangle(*first, *point, *(point + 1), color);
}
void RenderSurface::text(Vec position, std::string_view words, unsigned size, Color color) {
    if (const auto* font = resources_.font()) {
        flush();
        sf::Text text(*font, std::string(words), size);
        text.setPosition(sfPoint(position));
        text.setFillColor(sfColor(color));
        window_.draw(text);
        return;
    }
    const auto pixel = std::max(1.f, static_cast<float>(size) / 8);
    float x = position.x;
    for (char letter : words) {
        const auto rows = glyph(letter);
        for (std::size_t y = 0; y < rows.size(); ++y) {
            for (int col = 0; col < 5; ++col) {
                if (rows[y] & (1 << (4 - col)))
                    box({x + pixel * col, position.y + pixel * y, pixel, pixel}, color);
            }
        }
        x += pixel * 6;
    }
}
bool RenderSurface::sprite(std::string_view id, Rect area, float time, bool flip, bool flash) {
    return animatedSprite(id, {}, area, time, flip, flash);
}
bool RenderSurface::animatedSprite(std::string_view id, std::string_view pose, Rect area,
                                  float time, bool flip, bool flash) {
    if (!sprites_.has(id, pose)) return false;
    flush();
    return sprites_.draw(window_, id, pose, area, time, flip, flash);
}
}
