#pragma once
#include "states/GameState.hpp"
#include <filesystem>
#include <memory>
#include <vector>

namespace pistachio {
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
