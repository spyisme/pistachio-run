#pragma once
#include "actors/Pickup.hpp"
#include "actors/Crate.hpp"
#include "actors/Player.hpp"
#include "actors/Projectile.hpp"
#include "actors/Enemies.hpp"
#include "graphics/Camera.hpp"
#include "world/Physics.hpp"
#include "graphics/Art.hpp"
#include "world/TileMap.hpp"
#include "graphics/Background.hpp"
#include <filesystem>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace pistachio {
enum class LevelStatus { Playing, Defeated, Cleared };
class Level {
public:
    Level(const std::filesystem::path& directory, int stage, int incomingScore = 0,
          std::unique_ptr<Player> traveler = {}, int incomingPistachios = 0);
    LevelStatus update(Controls controls, float dt);
    void renderBackground(Canvas& canvas) const;
    void renderWorld(Canvas& canvas) const;
    void renderHUD(Canvas& canvas) const;
    std::unique_ptr<Player> takePlayer() { return std::move(player_); }
    std::vector<Cue> takeCues() { return combat_.takeCues(); }
    const Player& player() const { return *player_; }
    const Enemy* boss() const;
    bool exitOpen() const;
    int score() const { return score_; }
    int stage() const { return stage_; }
    float progress() const { return std::clamp((player_->position().x - spawn_.x) / std::max(1.f, exit_.x - spawn_.x), 0.f, 1.f); }
    float cameraLeft() const { return camera_.left(); }
    Vec screenShake() const { return camera_.shakeOffset(); }
    std::string_view name() const { return name_; }
    static constexpr int stageCount = 5;
private:
    struct Checkpoint { Vec position; bool reached{}; };
    void load(const std::filesystem::path& path);
    bool readEntry(std::istream& row, std::string_view kind);
    void reachCheckpoints();
    void updateActors(UpdateContext& context);
    void resolveCombat(UpdateContext& context);
    void retireEntities();
    Vec lootOrigin(Rect body) const;
    int stage_, score_;
    std::string name_;
    District district_{District::Street};
    float width_{}, age_{}, intro_{3.0f}, notice_{};
    Vec spawn_{}, restart_{};
    Rect exit_{};
    bool requiresBoss_{}, checkpointNotice_{};
    TileMap tiles_;
    Background background_;
    std::vector<Checkpoint> checkpoints_;
    std::unique_ptr<Player> player_;
    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<std::unique_ptr<Pickup>> pickups_;
    std::vector<std::unique_ptr<Crate>> crates_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;
    Physics physics_;
    Combat combat_;
    Camera camera_;
    std::mt19937 lootRandom_;
};
}
