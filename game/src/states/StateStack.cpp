#include "states/StateStack.hpp"
#include "states/States.hpp"
#include <utility>

namespace pistachio {
StateStack::StateStack(std::filesystem::path levels) : levels_(std::move(levels)) {
    states_.push_back(std::make_unique<MenuState>());
}
bool StateStack::handle(const StateInput& input) {
    if (closed_) return false;
    states_.back()->handle(input, *this);
    return applyChange();
}
bool StateStack::update(float dt, Controls controls) {
    if (closed_) return false;
    states_.back()->update(dt, controls, *this);
    return applyChange();
}
void StateStack::render(SceneCanvas& canvas) const {
    for (const auto& state : states_) state->render(canvas);
}
void StateStack::replace(std::unique_ptr<GameState> state) {
    next_ = std::move(state);
    change_ = Change::Replace;
}
void StateStack::overlay(std::unique_ptr<GameState> state) {
    next_ = std::move(state);
    change_ = Change::Overlay;
}
void StateStack::dismiss() { change_ = Change::Dismiss; }
void StateStack::quit() { change_ = Change::Quit; }
std::vector<Cue> StateStack::takeSounds() { return std::exchange(sounds_, {}); }
bool StateStack::applyChange() {
    const auto change = std::exchange(change_, Change::None);
    if (change == Change::Replace) states_.clear();
    if (change == Change::Overlay || change == Change::Replace) states_.push_back(std::move(next_));
    if (change == Change::Dismiss && states_.size() > 1) states_.pop_back();
    if (change == Change::Quit) closed_ = true;
    return change != Change::None;
}
}
