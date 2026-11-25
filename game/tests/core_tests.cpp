#include "core/Level.hpp"
#include "core/UpdateContext.hpp"
#include "enemies/Desserts.hpp"
#include "entities/Pickups.hpp"
#include "states/StateStack.hpp"
#include "ui/Canvas.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace pistachio;

namespace {
constexpr float dt = 1.f / 120;
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
struct AuditCanvas final : SceneCanvas {
    void screen() override {}
    void world(float) override {}
    void box(Rect, Color) override { ++draws; }
    void disc(Vec, float, Color) override { ++draws; }
    void polygon(std::initializer_list<Vec>, Color) override { ++draws; }
    void text(Vec, std::string_view text, unsigned, Color) override {
        ++draws;
        paused |= text == "PAUSED";
        defeated |= text == "GAME OVER";
        won |= text == "YOU ESCAPED!";
    }
    bool sprite(std::string_view id, Rect area, float, bool, bool) override {
        if (id == "player") playerX = area.center().x;
        if (id == "items/pistachio") ++nuts;
        return false;
    }
    int draws{};
    int nuts{};
    float playerX{-100};
    bool paused{}, defeated{}, won{};
};
struct Fixture {
    Player player{{420, 556}};
    const PhysicsSystem physics;
    const std::vector<Rect> ground{{0, 618, 1700, 110}};
    CombatSystem combat;
    UpdateContext ctx{dt, physics, ground, combat, player};
};
void damageRules() {
    Player player({0, 0});
    player.restoreLives(200);
    check(player.lives() == Player::startingLives, "Life pickups must respect the five-life limit");
    check(!player.takeDamage({-5, {}, 0}), "Negative damage must be rejected");
    check(player.takeDamage({17, {90, -50}, 2}), "Valid damage must apply");
    check(player.lives() == 4 && player.velocity().x == 90 && player.slowed(), "A hit costs one life and applies knockback");
    check(!player.takeDamage({100, {}, 0}), "Invulnerability must reject follow-up hits");
    check(player.takeFallDamage() && player.lives() == 3, "A fall still costs a life during invulnerability");
    player.restoreLives(200);
    check(player.lives() == Player::startingLives, "Life pickups must restore up to five lives");
    DubaiChocolate armor({30, 0});
    check(armor.takeDamage({24, {}, 0}) && armor.health() == 81, "Armor must mitigate damage via virtual dispatch");
    PistachioJar jar({30, 0});
    check(jar.takeDamage({1000, {}, 0}) && jar.health() == 0, "Lethal damage must clamp to zero");
    jar.heal(100);
    check(!jar.alive(), "Health pickups must not revive defeated characters");
}
void weaponsAndTeams() {
    CombatSystem combat;
    const AttackContext attack{{36, 30}, 1, combat};
    Player player({40, 0});
    PistachioJar jar({60, 0});
    auto fists = makeWeapon(WeaponSlot::Fists);
    check(fists->unlimited() && fists->attack(attack), "Fists must work with unlimited ammo");
    check(!fists->attack(attack), "Cooldown must reject another punch");
    combat.resolve({&player, &jar});
    check(jar.health() == 19 && player.lives() == Player::startingLives, "Melee only damages the opposing team");
    fists->tick(1);
    check(fists->attack(attack), "Cooldown must recover");
    const auto knife = makeWeapon(WeaponSlot::Knife);
    check(knife->attack(attack) && knife->remainingCooldown() > fists->remainingCooldown(),
          "Knife must have its own attack timing");
    auto gun = makeWeapon(WeaponSlot::Gun);
    check(!gun->attack(attack), "The gun must reject an empty magazine");
    gun->refill(500);
    check(gun->ammo() == 48, "Refill must respect capacity");
    check(gun->attack(attack) && gun->ammo() == 47 && !gun->attack(attack), "The gun spends ammo only when firing");
    auto bomb = makeWeapon(WeaponSlot::Bomb);
    bomb->refill(1);
    check(bomb->attack(attack) && bomb->ammo() == 0, "Bomb must spend ammo");
    const auto shots = combat.takeShots();
    check(shots.size() == 2 && shots[0].blast == 0 && shots[1].blast > 100 && shots[1].gravity > 0,
          "Gun and bomb must produce distinct projectiles");
}
void collisions() {
    PhysicsSystem physics;
    const std::vector<Rect> solids{{0, 100, 500, 30}, {160, 0, 20, 100}, {15, 32, 35, 10}};
    const auto landing = physics.move({65, 0, 20, 20}, {0, 1800}, .1f, solids);
    check(landing.grounded && landing.position.y == 80 && landing.velocity.y == 0, "Vertical sweep must land on a floor");
    const auto wall = physics.move({110, 10, 20, 20}, {1200, 0}, .1f, solids);
    check(wall.wall && wall.position.x == 140, "Horizontal sweep must stop at a wall");
    const auto ceiling = physics.move({25, 57, 20, 20}, {0, -600}, .1f, solids);
    check(!ceiling.grounded && ceiling.position.y == 42, "Ceilings must stop upward velocity");
    Fixture fixture;
    Projectile pellet({{365, 583}, {3000, 0}, Team::Player, {24, {}, 0}});
    PistachioJar far({530, 559}), near({480, 559});
    fixture.ctx.dt = .09f;
    pellet.update(fixture.ctx);
    pellet.collide({&far, &fixture.player, &near}, fixture.combat);
    check(pellet.expired() && near.health() == 14 && far.health() == 38 && fixture.player.lives() == Player::startingLives,
          "A fast shot must hit the nearest enemy and pass through its own team");
    Projectile bomb({{482, 587}, {}, Team::Player, {40, {350, -100}, 0}, {255, 110, 100}, 1, 15, 0, 120});
    bomb.update(fixture.ctx);
    bomb.collide({&fixture.player, &near, &far}, fixture.combat);
    fixture.combat.resolve({&fixture.player, &near, &far});
    check(far.health() == 0 && fixture.player.lives() == Player::startingLives && far.velocity().x > 0,
          "Explosion damage and outward knockback must respect team filtering");
}
void enemyPatterns() {
    Fixture f;
    auto jar = makeEnemy("jar", {200, 559});
    auto hopping = makeEnemy("ashtota", {200, 568});
    auto ranged = makeEnemy("konafa", {200, 569});
    auto charge = makeEnemy("croissant", {200, 563});
    auto cold = makeEnemy("icecream", {200, 541});
    bool jumped = false, charged = false, fired = false, frosted = false;
    for (int i = 0; i < 420; ++i) {
        f.combat.beginStep(dt);
        for (auto* enemy : {jar.get(), hopping.get(), ranged.get(), charge.get(), cold.get()})
            enemy->update(f.ctx);
        f.combat.resolve({});
        jumped |= hopping->position().y < 505;
        charged |= std::abs(charge->velocity().x) > 420;
        for (const auto& shot : f.combat.takeShots()) {
            fired |= shot.damage.points == 16;
            frosted |= shot.damage.slowSeconds > 1;
        }
    }
    check(jar->position().x > 300 && jumped && charged && fired && frosted, "Enemy patterns must differ");
    const auto volleySize = [&f](KingPistachio& boss) {
        for (int i = 0; i < 650; ++i) {
            f.combat.beginStep(dt);
            boss.update(f.ctx);
            f.combat.resolve({});
            const auto shots = f.combat.takeShots();
            if (!shots.empty()) return shots.size();
        }
        return std::size_t{0};
    };
    KingPistachio calm({880, 473}), angry({880, 473});
    check(angry.takeDamage({250, {}, 0}), "Damage must start the boss's second phase");
    check(volleySize(calm) == 3 && volleySize(angry) == 5, "Boss phase two must change its attacks");
}
void checkpointAndDeath(const std::filesystem::path& data) {
    Level level(data, 1);
    bool checkpoint = false;
    for (int attempt = 0; attempt < 2200 && level.player().position().x < 2100; ++attempt) {
        const auto x = level.player().position().x;
        const bool jump = (x > 795 && x < 920) || (x > 1717 && x < 1835);
        check(level.update({1, true, jump, true, 1}, dt) == LevelStatus::Playing, "Stage must allow checkpoint approach");
        for (auto cue : level.takeCues()) checkpoint |= cue == Cue::Checkpoint;
        if (x > 1990) break;
    }
    check(checkpoint, "Touching a checkpoint must emit a recovery cue");
    const int lives = level.player().lives();
    bool recovered = false;
    for (int i = 0; i < 500; ++i) {
        const auto x = level.player().position().x;
        level.update({x > 2860 ? 0 : 1, true, x > 2405 && x < 2520, true, 2}, dt);
        if (i > 45 && level.player().position().x < 2130 && level.player().lives() < lives) {
            recovered = true;
            break;
        }
    }
    check(recovered, "A missed jump must return the player to the active checkpoint");
    Level doomed(data, 1);
    auto status = LevelStatus::Playing;
    for (int i = 0; i < 3600 && status == LevelStatus::Playing; ++i) {
        const auto& p = doomed.player();
        const int move = p.position().x < 955 ? 1 : -1;
        status = doomed.update({move, false, false, false, -1}, dt);
        doomed.takeCues();
    }
    check(status == LevelStatus::Defeated, "Repeated falls must result in a game over");
    Level retry(data, 1);
    check(retry.player().lives() == Player::startingLives && retry.score() == 0, "Retry must restore the stage's starting state");
}
void animationAndRewards(const std::filesystem::path& fixtures) {
    const std::vector<AnimationFrame> frames{{0, 0, 27, 44, {12, 43}}, {36, 0, 32, 48, {15, 46}}};
    const Animation loop(frames, 8, true), once(frames, 8, false);
    check(loop.frame(.17f).x == 36 && loop.frame(.26f).x == 0 && once.frame(5.f).pivot.y == 46,
          "Clips must use frame rectangles, loop or hold their last frame");
    Animator animator;
    animator.advance(Pose::Attack, .08f);
    animator.advance(Pose::Attack, .08f);
    check(animator.time() > 0, "Animation must advance within a pose");
    animator.advance(Pose::Hurt, .08f);
    check(animator.time() == 0 && animator.clip() == "hurt", "Changing pose must restart the clock");

    Fixture f;
    const auto pickup = [&f](std::string_view id, int amount, int score = 0) {
        auto item = makePickup(id, f.player.position(), amount);
        check(static_cast<bool>(item), "Pickup must be registered");
        item->update(f.ctx);
        check(item->collected() && item->score() == score, "Pickup must apply its own reward exactly once");
        item->update(f.ctx);
    };
    check(f.player.takeDamage({25, {}, 0}) && f.player.takeFallDamage(), "Damage must set up the life pickup test");
    pickup("life", 1);
    check(f.player.lives() == 4, "A heart pickup must restore one life");
    pickup("life", 2);
    check(f.player.lives() == Player::startingLives, "Extra life pickups must respect the five-life limit");
    pickup("lotus", 7);
    pickup("nutella", 3);
    check(f.player.ammo(WeaponSlot::Gun) == 7 && f.player.ammo(WeaponSlot::Bomb) == 3, "Refills must affect the right slots");
    pickup("speed", 4);
    pickup("jump", 5);
    pickup("shield", 6);
    for (int i = 0; i < 130; ++i) f.player.update(f.ctx);
    check(!f.player.takeDamage({20, {}, 0}) && f.player.remaining(PowerUp::Speed) < 4 &&
          f.player.remaining(PowerUp::Jump) > 0, "Timed boosts must tick and shields must block damage");
    pickup("pistachio", 0, 10);
    pickup("golden", 0, 50);
    pickup("star", 100, 100);
    pickup("key", 1);
    check(f.player.pistachios() == 2 && f.player.keys() == 1, "Nuts and keys must be counted exactly once");
    BreakableCrate locked(f.player.position(), "star", 100, true);
    check(!locked.takeDamage({100, {}, 0}), "Locked crates require a key");
    locked.update(f.ctx);
    check(!locked.alive() && f.player.keys() == 0, "A key must open a nearby crate and be consumed");
    BreakableCrate ordinary(f.player.position(), "golden", 0, false);
    f.combat.hit(Team::Player, ordinary, {32, {}, 0}, {255, 180, 90});
    check(!ordinary.alive(), "Crates must accept weapon damage through CombatTarget");

    const std::array<std::string_view, 7> ids{"jar", "ashtota", "konafa", "croissant", "icecream", "dubai", "king"};
    const std::array<int, 7> minimum{1, 2, 3, 2, 3, 5, 25};
    const std::array<int, 7> maximum{3, 4, 5, 4, 5, 8, 40};
    std::mt19937 random(5);
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const auto enemy = makeEnemy(ids[i], {800, 556});
        check(enemy->startDeath() && !enemy->startDeath(), "An enemy must enter death once");
        for (int roll = 0; roll < 12; ++roll) {
            const auto nuts = enemy->loot().drop({800, 618}, random);
            check(nuts.size() >= static_cast<std::size_t>(minimum[i]) &&
                  nuts.size() <= static_cast<std::size_t>(maximum[i]), "Each dessert must use its specified loot range");
        }
    }
    PistachioPickup bouncing({900, 550}, {80, -220});
    float highest = bouncing.position().y;
    for (int i = 0; i < 480; ++i) {
        bouncing.update(f.ctx);
        highest = std::min(highest, bouncing.position().y);
    }
    check(highest < 535 && bouncing.bounds().bottom() == 618 && !bouncing.collected(),
          "Dropped nuts must arc, settle on solid ground and persist");

    Level level(fixtures, 1);
    for (int i = 0; i < 300 && level.score() < 100; ++i) {
        level.update({0, false, false, true, 2}, dt);
        level.takeCues();
    }
    AuditCanvas atDeath;
    level.renderWorld(atDeath);
    check(level.score() == 100 && atDeath.nuts >= 1 && atDeath.nuts <= 3,
          "A defeated jar must immediately award its defeat score and spawn normal pistachios");
    for (int i = 0; i < 530; ++i) level.update({}, dt);
    AuditCanvas later;
    level.renderWorld(later);
    check(later.nuts + level.player().pistachios() == atDeath.nuts &&
          level.score() == 100 + level.player().pistachios() * 10,
          "Death animation and retirement must never duplicate loot or score");
}
void stateTransitions(const std::filesystem::path& data) {
    StateStack stack(data);
    check(stack.handle({Action::Click, {380, 330}}), "Start button must open play");
    const Controls right{1, true, false, false, -1};
    for (int i = 0; i < 70; ++i) stack.update(dt, right);
    AuditCanvas beforePause;
    stack.render(beforePause);
    check(beforePause.playerX > 150, "Play must consume movement input");
    check(stack.handle({Action::Cancel}), "Esc must push the pause overlay");
    for (int i = 0; i < 150; ++i) stack.update(dt, right);
    AuditCanvas paused;
    stack.render(paused);
    check(paused.paused && paused.playerX == beforePause.playerX, "Pause must preserve and freeze the play state");
    check(stack.handle({Action::Confirm}), "Resume button must dismiss the pause overlay");
    for (int i = 0; i < 30; ++i) stack.update(dt, right);
    AuditCanvas resumed;
    stack.render(resumed);
    check(!resumed.paused && resumed.playerX > paused.playerX, "Resume must continue the same play state");
    for (int i = 0; i < 3000 && !stack.update(dt, right); ++i) {}
    AuditCanvas dead;
    stack.render(dead);
    check(dead.defeated, "Death must open the game-over overlay");
    check(stack.handle({Action::Restart}), "R must restart from the game-over screen");
    AuditCanvas retry;
    stack.render(retry);
    check(!retry.defeated && retry.playerX == 126, "Retry must reset the stage and dismiss the game-over overlay");
}
void campaign(const std::filesystem::path& data) {
    constexpr std::array<std::array<float, 5>, Level::stageCount> jumps{{
        {830, 1750, 2382, 2725, 6000},
        {821, 1451, 2030, 2695, 3195},
        {813, 1220, 1890, 2650, 6000},
        {870, 1225, 2000, 2410, 3110},
        {510, 842, 1460, 1855, 6000}
    }};
    std::unique_ptr<Player> traveler;
    StateStack stack(data);
    stack.handle({Action::Confirm});
    int score = 0;
    for (int stage = 1; stage <= Level::stageCount; ++stage) {
        Level level(data, stage, score, std::move(traveler));
        check(level.exitOpen() == (stage != Level::stageCount), "Only the final exit starts locked");
        auto status = LevelStatus::Playing;
        auto jump = jumps[stage - 1].begin();
        const auto end = jumps[stage - 1].end();
        int lastX = 0;
        int lastLives = level.player().lives();
        std::string trail;
        std::string jumpsTaken;
        for (int i = 0; i < 12000 && status == LevelStatus::Playing; ++i) {
            const auto& p = level.player();
            const int x = static_cast<int>(p.position().x);
            bool jumpNow = false;
            if (x + 150 < lastX) jump = std::lower_bound(jumps[stage - 1].begin(), end, static_cast<float>(x));
            if (jump != end && x >= *jump && p.grounded()) {
                jumpNow = true;
                ++jump;
                jumpsTaken += " (" + std::to_string(x) + "," + std::to_string(static_cast<int>(p.position().y)) + ")";
            }
            auto slot = p.unlocked(WeaponSlot::Gun) ? 2 : p.unlocked(WeaponSlot::Knife) ? 1 : 0;
            int move = 1;
            if (stage == 2 && x >= 3810 && x < 3850 && p.grounded()) jumpNow = true;
            if (stage == Level::stageCount && x > 2630) {
                if (const auto* king = level.boss()) {
                    const auto distance = king->position().x - p.position().x;
                    if (std::abs(distance) < 560) {
                        move = (distance < 0 ? -1 : 1);
                        if (std::abs(distance) < 300 && p.grounded()) jumpNow = true;
                        if (std::abs(distance) > 245 && std::abs(distance) < 520 &&
                            p.unlocked(WeaponSlot::Bomb) && i % 200 < 110) slot = 3;
                        if (std::abs(distance) > 325 && std::abs(distance) < 480 && i % 6 != 0) move = 0;
                    }
                }
            }
            lastX = x;
            const Controls input{move, true, jumpNow, true, slot};
            status = level.update(input, dt);
            const auto changedState = stack.update(dt, input);
            check(changedState == (status != LevelStatus::Playing), "Play must transition on exit or death");
            stack.takeSounds();
            level.takeCues();
            if (lastLives != level.player().lives()) {
                lastLives = level.player().lives();
                trail += " (" + std::to_string(x) + "," + std::to_string(lastLives) + ")";
            }
        }
        const auto diagnostics = "Stage " + std::to_string(stage) + " must be clearable. x=" +
            std::to_string(level.player().position().x) + " lives=" + std::to_string(level.player().lives()) +
            " score=" + std::to_string(level.score()) + " ammo=" + std::to_string(level.player().weapon().ammo()) +
            " boss=" + std::to_string(level.boss() ? level.boss()->health() : 0) +
            " damage and healing" + trail + " jumps" + jumpsTaken;
        check(status == LevelStatus::Cleared, diagnostics);
        AuditCanvas renderer;
        level.renderBackground(renderer);
        level.renderWorld(renderer);
        level.renderHUD(renderer);
        check(renderer.draws > 100, "World and HUD must draw without optional sprites");
        score = level.score();
        if (stage == Level::stageCount) check(!level.boss() && score >= 2500, "Victory must include a defeated boss and its points");
        traveler = level.takePlayer();
    }
    AuditCanvas victory;
    stack.render(victory);
    check(victory.won && stack.handle({Action::Confirm}), "Campaign completion must offer replay");
    AuditCanvas replay;
    stack.render(replay);
    check(replay.playerX == 126, "Replay must spawn the player in stage one");
}
}
int main(int argc, char** argv) {
    try {
        check(argc == 3, "Expected the level-data and fixture directories");
        damageRules();
        weaponsAndTeams();
        collisions();
        enemyPatterns();
        checkpointAndDeath(argv[1]);
        stateTransitions(argv[1]);
        animationAndRewards(argv[2]);
        campaign(argv[1]);
        std::cout << "Combat, movement, animation, loot, pickups, state transitions, and the complete campaign passed.\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
