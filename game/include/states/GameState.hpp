#pragma once
#include "core/Types.hpp"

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
}
