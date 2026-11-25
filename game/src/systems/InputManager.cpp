#include "systems/InputManager.hpp"

namespace pistachio {
namespace {
using Key = sf::Keyboard::Key;
constexpr int lastSlot = static_cast<int>(WeaponSlot::Count) - 1;
static_assert(lastSlot < 9);
}
bool InputManager::down(Key key) const { return keys_[static_cast<std::size_t>(key)]; }
std::optional<StateInput> InputManager::handle(const sf::Event& event, Vec cursor) {
    if (event.is<sf::Event::FocusLost>()) {
        keys_.fill(false);
        mouse_ = false;
        clearTransient();
        return StateInput{Action::FocusLost};
    }
    if (const auto* pressed = event.getIf<sf::Event::KeyPressed>()) {
        const auto key = pressed->code;
        if (key == Key::Unknown) return {};
        keys_[static_cast<std::size_t>(key)] = true;
        if (key == Key::W) jumpPressed_ = true;
        if (key == Key::L) attackPressed_ = true;
        const int number = static_cast<int>(key) - static_cast<int>(Key::Num1);
        const int keypad = static_cast<int>(key) - static_cast<int>(Key::Numpad1);
        if (number >= 0 && number <= lastSlot) slot_ = number;
        if (keypad >= 0 && keypad <= lastSlot) slot_ = keypad;
        if (key == Key::Enter || key == Key::Space) return StateInput{Action::Confirm};
        if (key == Key::Escape) return StateInput{Action::Cancel};
        if (key == Key::R) return StateInput{Action::Restart};
        if (key == Key::Up || key == Key::W) return StateInput{Action::Up};
        if (key == Key::Down || key == Key::S) return StateInput{Action::Down};
    }
    if (const auto* released = event.getIf<sf::Event::KeyReleased>()) {
        if (released->code != Key::Unknown) keys_[static_cast<std::size_t>(released->code)] = false;
    }
    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>();
        pressed && pressed->button == sf::Mouse::Button::Left) {
        mouse_ = attackPressed_ = true;
        return StateInput{Action::Click, cursor};
    }
    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>();
        released && released->button == sf::Mouse::Button::Left) mouse_ = false;
    return {};
}
Controls InputManager::sample() {
    Controls controls;
    controls.move = static_cast<int>(down(Key::Right) || down(Key::D)) -
                    static_cast<int>(down(Key::Left) || down(Key::A));
    controls.sprint = down(Key::LShift) || down(Key::RShift);
    controls.jump = jumpPressed_;
    controls.attack = attackPressed_ || mouse_ || down(Key::L);
    controls.slot = slot_;
    clearTransient();
    return controls;
}
void InputManager::clearTransient() {
    jumpPressed_ = attackPressed_ = false;
    slot_ = -1;
}
}
