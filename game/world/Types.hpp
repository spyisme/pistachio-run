#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace pistachio {
struct Vec {
    float x{}, y{};
    Vec operator+(Vec other) const { return {x + other.x, y + other.y}; }
    Vec operator-(Vec other) const { return {x - other.x, y - other.y}; }
    Vec operator*(float scale) const { return {x * scale, y * scale}; }
};
struct Rect {
    float x{}, y{}, w{}, h{};
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    Vec center() const { return {x + w / 2, y + h / 2}; }
    bool overlaps(Rect b) const {
        return x < b.right() && right() > b.x && y < b.bottom() && bottom() > b.y;
    }
};
struct Color { std::uint8_t r, g, b, a{255}; };
enum class Team { Player, Dessert };
enum class WeaponSlot { Fists, Knife, Gun, Bomb, Count };
enum class Cue { Jump, Attack, Hit, Pickup, Checkpoint, Clear, Explosion, Defeat, Fall,
                 Sticky, Dazed, Singed, Unsteady, Freeze, Jammed, Heavy, Count };
enum class Ailment { None, Sticky, Dazed, Singed, Unsteady, Frozen, Jammed, Heavy };
struct AilmentInfo { std::string_view label; Color color; Cue sound; };
inline const AilmentInfo& ailmentInfo(Ailment ailment) {
    static constexpr AilmentInfo effects[]{
        {"", {255, 255, 255}, Cue::Hit},
        {"STICKY", {184, 236, 102}, Cue::Sticky},
        {"DAZED", {243, 202, 126}, Cue::Dazed},
        {"SINGED", {255, 150, 86}, Cue::Singed},
        {"UNSTEADY", {255, 210, 130}, Cue::Unsteady},
        {"FROZEN", {156, 237, 255}, Cue::Freeze},
        {"GUN JAMMED", {228, 135, 93}, Cue::Jammed},
        {"WEIGHED DOWN", {234, 166, 249}, Cue::Heavy}
    };
    return effects[static_cast<int>(ailment)];
}

struct Damage {
    int points{};
    Vec impulse{};
    float slowSeconds{};
    Ailment ailment{Ailment::None};
    float ailmentSeconds{};
};
struct Controls {
    int move{};
    bool sprint{}, jump{}, attack{};
    int slot{-1};
};
inline int direction(float x) { return x < 0 ? -1 : 1; }
inline constexpr float viewWidth = 1280, viewHeight = 720;
}
