#include "core/Level.hpp"
#include "core/UpdateContext.hpp"
#include "enemies/Desserts.hpp"
#include "entities/Pickups.hpp"
#include "ui/Canvas.hpp"
#include "ui/HUD.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace pistachio {
Level::Level(const std::filesystem::path& directory, int stage, int incomingScore,
             std::unique_ptr<Player> traveler, int incomingPistachios)
    : stage_(stage), score_(incomingScore), player_(std::move(traveler)),
      lootRandom_(19351u + static_cast<unsigned>(stage)) {
    if (stage < 1 || stage > stageCount) throw std::invalid_argument("Unknown stage");
    static constexpr std::array names{"Pistachio Invasion", "Ashtota Alley", "Frost Market",
                                      "Chocolate Works", "Royal Pistachio Palace"};
    static constexpr std::array districts{District::Street, District::Shop, District::Street,
                                          District::Shop, District::Factory};
    name_ = names[static_cast<std::size_t>(stage - 1)];
    district_ = districts[static_cast<std::size_t>(stage - 1)];
    load(directory / (std::to_string(stage) + ".level"));
    if (player_) {
        player_->respawn(spawn_);
        player_->restoreLives(1);
    } else {
        player_ = std::make_unique<Player>(spawn_);
        player_->restorePistachios(incomingPistachios);
        if (stage >= 2) {
            player_->obtain(WeaponSlot::Knife, 0);
            player_->obtain(WeaponSlot::Gun, 14);
        }
        if (stage >= 3) player_->obtain(WeaponSlot::Bomb, 3);
    }
    restart_ = spawn_;
    camera_.snap(player_->bounds().center().x, width_);
}
void Level::load(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path.string());
    std::string line;
    int lineNumber = 0;
    bool hasSpawn = false;
    while (std::getline(file, line)) {
        ++lineNumber;
        std::istringstream row(line);
        std::string verb;
        if (!(row >> verb) || verb.front() == '#') continue;
        bool parsed = false;
        if (verb == "width") {
            parsed = static_cast<bool>(row >> width_) && width_ >= viewWidth;
        } else if (verb == "spawn") {
            hasSpawn = parsed = static_cast<bool>(row >> spawn_.x >> spawn_.y);
        } else if (verb == "platform" || verb == "ledge" || verb == "hazard" || verb == "exit") {
            Rect area;
            parsed = static_cast<bool>(row >> area.x >> area.y >> area.w >> area.h) && area.w > 0 && area.h > 0;
            if (parsed && verb == "exit") exit_ = area;
            if (parsed && verb == "platform") tiles_.addSolid(area);
            if (parsed && verb == "ledge") tiles_.addLedge(area);
            if (parsed && verb == "hazard") tiles_.addHazard(area);
        } else if (verb == "checkpoint") {
            Vec point;
            parsed = static_cast<bool>(row >> point.x >> point.y);
            if (parsed) checkpoints_.push_back({point, false});
        } else if (verb == "enemy" || verb == "pickup" || verb == "crate" || verb == "locked_crate") {
            std::string id;
            Vec point;
            if (row >> id >> point.x >> point.y) {
                if (verb == "enemy") {
                    auto enemy = makeEnemy(id, point);
                    parsed = static_cast<bool>(enemy);
                    if (enemy) {
                        requiresBoss_ = requiresBoss_ || enemy->isBoss();
                        enemies_.push_back(std::move(enemy));
                    }
                } else {
                    int amount{};
                    if (row >> amount && amount >= 0) {
                        auto pickup = makePickup(id, point, amount);
                        parsed = static_cast<bool>(pickup);
                        if (parsed && verb == "pickup") pickups_.push_back(std::move(pickup));
                        if (parsed && verb != "pickup")
                            crates_.push_back(std::make_unique<BreakableCrate>(point, id, amount, verb == "locked_crate"));
                    }
                }
            }
        }
        std::string extra;
        if (!parsed || (row >> extra && extra.front() != '#'))
            throw std::runtime_error(path.string() + ":" + std::to_string(lineNumber) + " invalid level entry");
    }
    if (!hasSpawn || width_ == 0 || exit_.w == 0 || tiles_.solids().empty() || (stage_ == stageCount && !requiresBoss_))
        throw std::runtime_error("Incomplete level: " + path.string());
    tiles_.addSolid({-40, 0, 40, 800});
    tiles_.addSolid({width_, 0, 40, 800});
}
const Enemy* Level::boss() const {
    for (const auto& enemy : enemies_) if (enemy->isBoss() && enemy->alive()) return enemy.get();
    return nullptr;
}
bool Level::exitOpen() const { return !requiresBoss_ || !boss(); }
void Level::checkpoints() {
    for (auto& marker : checkpoints_) {
        const auto p = marker.position;
        if (marker.reached || !player_->bounds().overlaps({p.x - 31, p.y - 95, 105, 167})) continue;
        marker.reached = true;
        restart_ = p;
        player_->restoreLives(1);
        combat_.cue(Cue::Checkpoint);
        notice_ = 2.4f;
        checkpointNotice_ = true;
    }
}
Vec Level::lootOrigin(Rect body) const {
    const auto center = body.center();
    Vec best{restart_.x + 21, restart_.y + 38};
    float cost = width_ + 1500;
    const auto consider = [&](Rect solid) {
        if (solid.x < 0 || solid.x >= width_ || solid.w < 36) return;
        const auto x = std::clamp(center.x, solid.x + 17, solid.right() - 17);
        const float distance = std::abs(center.x - x) * 2 + std::abs(body.bottom() - solid.y) +
                               (solid.y < center.y && body.y < 800 ? 960.f : 0.f);
        if (distance >= cost) return;
        cost = distance;
        best = {x, std::clamp(body.bottom(), 30.f, solid.y)};
    };
    for (const auto solid : tiles_.solids()) consider(solid);
    for (const auto ledge : tiles_.ledges()) consider(ledge);
    return best;
}
void Level::retireEntities() {
    for (const auto& enemy : enemies_) {
        if ((enemy->alive() && enemy->position().y < 920) || !enemy->startDeath()) continue;
        score_ += enemy->points();
        combat_.cue(Cue::Defeat);
        combat_.effect(Effect::Impact, enemy->bounds().center(), {221, 225, 119});
        combat_.particles().score(enemy->bounds().center(), enemy->points(), {252, 212, 126});
        auto loot = enemy->loot().drop(lootOrigin(enemy->bounds()), lootRandom_);
        for (auto& nut : loot) pickups_.push_back(std::move(nut));
        if (enemy->isBoss()) {
            combat_.cue(Cue::Clear);
            notice_ = 3;
            checkpointNotice_ = false;
        }
    }
    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(), [](const auto& enemy) {
        return enemy->deathFinished() || enemy->position().y >= 920;
    }), enemies_.end());
    crates_.erase(std::remove_if(crates_.begin(), crates_.end(), [this](const auto& crate) {
        if (crate->alive()) return false;
        combat_.effect(Effect::Crate, crate->bounds().center(), {214, 149, 86});
        combat_.cue(Cue::Hit);
        if (auto item = makePickup(crate->loot(), crate->position(), crate->amount()))
            pickups_.push_back(std::move(item));
        return true;
    }), crates_.end());
    pickups_.erase(std::remove_if(pickups_.begin(), pickups_.end(), [this](const auto& pickup) {
        if (pickup->collected()) {
            score_ += pickup->score();
            combat_.effect(Effect::Collect, pickup->bounds().center(), pickup->color());
            combat_.particles().score(pickup->bounds().center(), pickup->score(), pickup->color());
        }
        return pickup->collected() || pickup->expired();
    }), pickups_.end());
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(), [](const auto& projectile) {
        return projectile->expired();
    }), projectiles_.end());
}
void Level::updateActors(UpdateContext& ctx) {
    const Rect beforeJump = player_->bounds();
    player_->update(ctx);
    checkpoints();
    for (auto& pickup : pickups_) pickup->update(ctx);
    for (auto& enemy : enemies_) enemy->update(ctx);
    for (auto& crate : crates_) {
        crate->update(ctx);
        const auto body = player_->bounds();
        const auto box = crate->bounds();
        if (beforeJump.y >= box.bottom() && body.y < box.bottom() &&
            body.right() > box.x && body.x < box.right())
            combat_.hit(Team::Player, *crate, {32, {}, 0}, {255, 204, 121});
    }
}
void Level::resolveCombat(UpdateContext& ctx) {
    // These borrowed pointers stay valid through hit resolution. Erasure happens afterward.
    std::vector<CombatTarget*> targets;
    targets.reserve(enemies_.size() + crates_.size() + 1);
    targets.push_back(player_.get());
    for (auto& enemy : enemies_) if (enemy->alive()) targets.push_back(enemy.get());
    for (auto& crate : crates_) if (crate->alive()) targets.push_back(crate.get());
    for (auto& projectile : projectiles_) {
        projectile->update(ctx);
        projectile->collide(targets, combat_);
    }
    for (const Rect hazard : tiles_.hazards()) {
        if (!player_->bounds().overlaps(hazard) || player_->invulnerable()) continue;
        combat_.strike(Team::Dessert, hazard, {21, {-direction(player_->velocity().x) * 305.f, -540}, 0},
                       {255, 105, 115});
        break;
    }
    combat_.resolve(targets);
    const auto shots = combat_.takeShots();
    for (const auto& shot : shots) projectiles_.push_back(std::make_unique<Projectile>(shot));
}
LevelStatus Level::update(Controls input, float dt) {
    dt = std::clamp(dt, 0.f, 1.f / 30);
    age_ += dt;
    intro_ = std::max(0.f, intro_ - dt);
    notice_ = std::max(0.f, notice_ - dt);
    combat_.beginStep(dt);
    UpdateContext ctx{dt, physics_, tiles_.solids(), combat_, *player_, &tiles_.ledges()};
    if (!player_->alive()) {
        player_->update(ctx);
        camera_.tickShake(dt);
        return player_->deathFinished() ? LevelStatus::Defeated : LevelStatus::Playing;
    }

    player_->setControls(input);
    updateActors(ctx);
    resolveCombat(ctx);
    retireEntities();

    if (player_->alive() && player_->position().y > 800) {
        if (player_->takeFallDamage()) combat_.cue(Cue::Fall);
        if (player_->alive()) {
            player_->respawn(restart_);
            camera_.snap(player_->bounds().center().x, width_);
        }
    }
    if (!player_->alive()) {
        camera_.startDeathShake();
        player_->update(ctx);
        camera_.tickShake(dt);
        return LevelStatus::Playing;
    }
    camera_.update(player_->bounds().center().x, player_->velocity().x * .23f, width_, dt);
    if (exitOpen() && exit_.overlaps(player_->bounds())) return LevelStatus::Cleared;
    return LevelStatus::Playing;
}
void Level::renderBackground(Canvas& canvas) const { background_.render(canvas, district_, camera_.left(), age_); }
void Level::renderWorld(Canvas& canvas) const {
    const Rect visible{camera_.left() - 100, -200, viewWidth + 200, 1100};
    tiles_.render(canvas, district_, visible, width_);
    const auto door = exit_;
    const Color exitColor = exitOpen() ? Color{160, 248, 174} : Color{249, 114, 116};
    if (!canvas.sprite("tiles/exit", door, 0, false, !exitOpen())) {
        canvas.box({door.x - 9, door.y - 10, door.w + 18, door.h + 10}, {44, 35, 62});
        canvas.box(door, exitColor);
        canvas.box({door.x + 9, door.y + 12, door.w - 18, door.h - 12}, {26, 33, 53});
    }
    canvas.text({door.x - (exitOpen() ? 0.f : 13.f), door.y - 34}, exitOpen() ? "EXIT >" : "LOCKED", 20, exitColor);
    for (const auto& marker : checkpoints_) {
        const auto p = marker.position;
        if (marker.reached) canvas.disc(p + Vec{30, -24}, 37, {207, 241, 107, 70});
        if (canvas.sprite("items/checkpoint", {p.x, p.y - 37, 63, 99}, 0, false, false)) continue;
        canvas.box({p.x + 8, p.y - 52, 6, 111}, {53, 44, 66});
        const Color flag = marker.reached ? Color{190, 247, 124} : Color{253, 190, 102};
        canvas.polygon({{p.x + 14, p.y - 52}, {p.x + 71, p.y - 42}, {p.x + 14, p.y - 22}}, flag);
    }
    for (const auto& crate : crates_) if (crate->bounds().overlaps(visible)) crate->render(canvas);
    for (const auto& pickup : pickups_) if (pickup->bounds().overlaps(visible)) pickup->render(canvas);
    for (const auto& enemy : enemies_) if (enemy->bounds().overlaps(visible)) enemy->render(canvas);
    for (const auto& projectile : projectiles_) if (projectile->bounds().overlaps(visible)) projectile->render(canvas);
    player_->render(canvas);
    combat_.particles().render(canvas);
}
void Level::renderHUD(Canvas& canvas) const {
    const auto intensity = camera_.deathFlash();
    if (intensity > 0) {
        const Color color{211, 41, 58, static_cast<std::uint8_t>(intensity * 98)};
        canvas.box({-15, -15, viewWidth + 30, 24}, color);
        canvas.box({-15, viewHeight - 9, viewWidth + 30, 24}, color);
        canvas.box({-15, 9, 24, viewHeight - 18}, color);
        canvas.box({viewWidth - 9, 9, 24, viewHeight - 18}, color);
    }
    HUD{}.render(canvas, *this, intro_, notice_, checkpointNotice_);
}
}
