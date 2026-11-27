#pragma once
#include "world/Types.hpp"
#include <filesystem>
#include <memory>
#include <vector>

namespace pistachio {
class StateStack;
class SceneCanvas;
enum class Action { Confirm, Cancel, Restart, Up, Down, Click, FocusLost };
struct StateInput { Action action; Vec cursor{}; };

class GameState {
public:
    virtual ~GameState() = default;
    virtual void handle(const StateInput& input, StateStack& state) = 0;
    virtual void update(float dt, Controls controls, StateStack& state) = 0;
    virtual void render(SceneCanvas& surface) const = 0;
};

class StateStack {
public:
    explicit StateStack(std::filesystem::path levels);
    bool handle(const StateInput& input);
    bool update(float dt, Controls controls);
    void render(SceneCanvas& canvas) const;
    void replace(std::unique_ptr<GameState> state);
    void overlay(std::unique_ptr<GameState> state);
    void dismiss();
    void quit();
    bool closed() const { return closed_; }
    const std::filesystem::path& levels() const { return levels_; }
    void play(Cue cue) { sounds_.push_back(cue); }
    std::vector<Cue> takeSounds();
private:
    enum class Change { None, Replace, Overlay, Dismiss, Quit };
    bool applyChange();
    std::filesystem::path levels_;
    std::vector<std::unique_ptr<GameState>> states_;
    std::unique_ptr<GameState> next_;
    std::vector<Cue> sounds_;
    Change change_{Change::None};
    bool closed_{};
};
}
