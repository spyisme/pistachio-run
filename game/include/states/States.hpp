#pragma once
#include "core/Level.hpp"
#include "states/GameState.hpp"
#include <optional>
#include <vector>

namespace pistachio {
class MenuOptions {
public:
    explicit MenuOptions(std::initializer_list<std::string_view> labels) : labels_(labels) {}
    std::optional<std::size_t> handle(const StateInput& input);
    void render(Canvas& canvas) const;
private:
    Rect button(std::size_t row) const;
    std::vector<std::string_view> labels_;
    std::size_t selected_{};
};
class MenuState final : public GameState {
public:
    void handle(const StateInput& input, StateStack& game) override;
    void update(float dt, Controls, StateStack& game) override;
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Start escape", "Quit"};
    float age_{};
};
class PlayState final : public GameState {
public:
    PlayState(const std::filesystem::path& path, int stage = 1, int score = 0,
              std::unique_ptr<Player> traveler = {}, int incomingPistachios = 0);
    void handle(const StateInput& input, StateStack& game) override;
    void update(float dt, Controls, StateStack& game) override;
    void render(SceneCanvas& surface) const override;
private:
    int entryScore_, entryPistachios_;
    Level level_;
};
class PauseState final : public GameState {
public:
    PauseState(int stage, int entryScore, int entryPistachios)
        : stage_(stage), entryScore_(entryScore), entryPistachios_(entryPistachios) {}
    void handle(const StateInput& input, StateStack& game) override;
    void update(float, Controls, StateStack&) override {}
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Resume", "Restart stage", "Main menu"};
    int stage_, entryScore_, entryPistachios_;
};
class GameOverState final : public GameState {
public:
    GameOverState(int stage, int entryScore, int score, int entryPistachios)
        : stage_(stage), entryScore_(entryScore), score_(score), entryPistachios_(entryPistachios) {}
    void handle(const StateInput& input, StateStack& game) override;
    void update(float, Controls, StateStack&) override {}
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Retry stage", "Main menu"};
    int stage_, entryScore_, score_, entryPistachios_;
};
class VictoryState final : public GameState {
public:
    VictoryState(int score, int nuts) : score_(score), nuts_(nuts) {}
    void handle(const StateInput& input, StateStack& game) override;
    void update(float dt, Controls, StateStack&) override { age_ += dt; }
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Replay from stage 1", "Main menu", "Quit"};
    int score_, nuts_;
    float age_{};
};
}
