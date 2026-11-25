#pragma once
#include "states/GameState.hpp"
#include <SFML/Window/Event.hpp>
#include <array>
#include <optional>

namespace pistachio {
class InputManager {
public:
    std::optional<StateInput> handle(const sf::Event& event, Vec cursor);
    Controls sample();
    void clearTransient();
private:
    bool down(sf::Keyboard::Key key) const;
    std::array<bool, static_cast<std::size_t>(sf::Keyboard::KeyCount)> keys_{};
    bool mouse_{}, attackPressed_{}, jumpPressed_{};
    int slot_{-1};
};
}
