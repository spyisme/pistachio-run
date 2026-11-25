#pragma once
#include "states/StateStack.hpp"
#include "systems/InputManager.hpp"
#include "systems/ResourceManager.hpp"

namespace pistachio {
class Game {
public:
    explicit Game(std::filesystem::path dataRoot);
    void run();
private:
    void events();

    sf::RenderWindow window_;
    ResourceManager resources_;
    RenderSurface surface_;
    InputManager input_;
    StateStack states_;
};
}
