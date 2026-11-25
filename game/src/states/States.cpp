#include "states/States.hpp"
#include "states/StateStack.hpp"
#include "ui/Canvas.hpp"
#include <cmath>
#include <string>

namespace pistachio {
namespace {
constexpr Color night{30, 25, 52}, ivory{255, 240, 205}, neon{218, 244, 125}, gold{255, 187, 102};
void panel(SceneCanvas& c, std::string_view title, std::string_view caption, Color accent) {
    c.screen();
    c.box({0, 0, viewWidth, viewHeight}, {20, 16, 37, 181});
    c.box({312, 127, 656, 448}, night);
    c.box({312, 127, 656, 7}, accent);
    c.text({348, 173}, title, 42, accent);
    c.text({350, 244}, caption, 20, ivory);
}
void start(StateStack& game, int stage = 1, int score = 0, int nuts = 0) {
    game.replace(std::make_unique<PlayState>(game.levels(), stage, score, nullptr, nuts));
}
void menu(StateStack& game) { game.replace(std::make_unique<MenuState>()); }
}
Rect MenuOptions::button(std::size_t row) const { return {349, 310 + static_cast<float>(row) * 68, 358, 50}; }
std::optional<std::size_t> MenuOptions::handle(const StateInput& input) {
    if (input.action == Action::Up) selected_ = (selected_ + labels_.size() - 1) % labels_.size();
    if (input.action == Action::Down) selected_ = (selected_ + 1) % labels_.size();
    if (input.action == Action::Confirm) return selected_;
    if (input.action == Action::Click) {
        for (std::size_t i = 0; i < labels_.size(); ++i) {
            const auto b = button(i);
            if (b.overlaps({input.cursor.x, input.cursor.y, 1, 1})) return i;
        }
    }
    return {};
}
void MenuOptions::render(Canvas& c) const {
    for (std::size_t i = 0; i < labels_.size(); ++i) {
        const auto b = button(i);
        const bool selected = i == selected_;
        c.box({b.x + 4, b.y + 5, b.w, b.h}, {17, 18, 36});
        c.box(b, selected ? neon : Color{67, 55, 85});
        if (selected) c.text({b.x + 15, b.y + 15}, ">", 21, night);
        c.text({b.x + 44, b.y + 15}, labels_[i], 21, selected ? night : ivory);
    }
}
void MenuState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { game.quit(); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game);
        else game.quit();
    }
}
void MenuState::update(float dt, Controls, StateStack&) { age_ += dt; }
void MenuState::render(SceneCanvas& c) const {
    c.screen();
    ParallaxBackground{}.render(c, District::Street, 114 + std::sin(age_ * .30f) * 103, age_);
    drawPlatform(c, {0, 614, viewWidth, 120}, District::Street, false);
    drawDessert(c, "king", {846, 244, 330, 350}, age_, -1, false);
    drawDessert(c, "jar", {765, 500, 98, 113}, age_ + 1, -1, false);
    drawDessert(c, "ashtota", {1080, 520, 133, 100}, age_ + 2, -1, false);
    c.box({82, 73, 684, 498}, {30, 25, 52, 242});
    c.box({82, 73, 684, 7}, gold);
    if (!c.sprite("ui/logo", {114, 88, 319, 184}, 0, false, false)) {
        c.text({120, 113}, "ESCAPE FROM", 56, ivory);
        c.text({115, 181}, "PISTACHIO", 76, neon);
    }
    c.text({121, 272}, "DESSERTS HAVE TAKEN OVER CAIRO", 18, gold);
    options_.render(c);
    c.text({121, 495}, "A / D  MOVE     W  JUMP     SHIFT  SPRINT", 16, ivory);
    c.text({121, 526}, "L / LMB  ATTACK     1-4  WEAPON     ESC  PAUSE", 16, ivory);
}
PlayState::PlayState(const std::filesystem::path& path, int stage, int score,
                     std::unique_ptr<Player> traveler, int incomingPistachios)
    : entryScore_(score), entryPistachios_(traveler ? traveler->pistachios() : incomingPistachios),
      level_(path, stage, score, std::move(traveler), entryPistachios_) {}
void PlayState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel || input.action == Action::FocusLost)
        game.overlay(std::make_unique<PauseState>(level_.stage(), entryScore_, entryPistachios_));
}
void PlayState::update(float dt, Controls controls, StateStack& game) {
    const auto status = level_.update(controls, dt);
    for (const auto cue : level_.takeCues()) game.play(cue);
    if (status == LevelStatus::Defeated)
        game.overlay(std::make_unique<GameOverState>(level_.stage(), entryScore_, level_.score(), entryPistachios_));
    if (status == LevelStatus::Cleared) {
        game.play(Cue::Clear);
        if (level_.stage() == Level::stageCount)
            game.replace(std::make_unique<VictoryState>(level_.score(), level_.player().pistachios()));
        else
            game.replace(std::make_unique<PlayState>(game.levels(), level_.stage() + 1, level_.score(),
                                                     level_.takePlayer()));
    }
}
void PlayState::render(SceneCanvas& c) const {
    c.shake(level_.screenShake());
    c.screen();
    level_.renderBackground(c);
    c.world(level_.cameraLeft());
    level_.renderWorld(c);
    c.screen();
    level_.renderHUD(c);
    c.shake({});
}
void PauseState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { game.dismiss(); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) game.dismiss();
        else if (*selection == 1) start(game, stage_, entryScore_, entryPistachios_);
        else menu(game);
    }
}
void PauseState::render(SceneCanvas& c) const {
    panel(c, "PAUSED", "Press Esc to resume", neon);
    options_.render(c);
}
void GameOverState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Restart) { start(game, stage_, entryScore_, entryPistachios_); return; }
    if (input.action == Action::Cancel) { menu(game); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game, stage_, entryScore_, entryPistachios_);
        else menu(game);
    }
}
void GameOverState::render(SceneCanvas& c) const {
    panel(c, "GAME OVER", "SCORE " + std::to_string(score_) + "   /   R TO RETRY", {255, 126, 119});
    options_.render(c);
}
void VictoryState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { menu(game); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game);
        else if (*selection == 1) menu(game);
        else game.quit();
    }
}
void VictoryState::render(SceneCanvas& c) const {
    c.screen();
    ParallaxBackground{}.render(c, District::Street, 340, age_);
    panel(c, "YOU ESCAPED!", "FINAL SCORE " + std::to_string(score_) + "   NUTS " + std::to_string(nuts_), neon);
    options_.render(c);
    for (int i = 0; i < 32; ++i) {
        const float y = std::fmod(i * 97.f + age_ * (28 + i % 5), viewHeight);
        const float x = (i % 2 ? 990.f : 22.f) + (i * 49) % 255;
        c.box({x + std::sin(y * .03f) * 8, y, 7, 9}, i % 3 ? neon : gold);
    }
}
}
