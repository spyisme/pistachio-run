#include "core/Game.hpp"
#include <stdexcept>

namespace pistachio {
namespace {
std::filesystem::path levelDirectory(const std::filesystem::path& dataRoot) {
    for (const auto& root : {dataRoot, std::filesystem::current_path(), std::filesystem::current_path() / "assets"}) {
        const auto levels = root / "levels";
        if (std::filesystem::is_regular_file(levels / "1.level")) return levels;
    }
    throw std::runtime_error("Level files are missing. Keep the levels folder beside the executable.");
}
}
Game::Game(std::filesystem::path dataRoot)
    : window_(sf::VideoMode({1280, 720}), "Escape from Pistachio"),
      surface_(window_, resources_), states_(levelDirectory(dataRoot)) {
    window_.setKeyRepeatEnabled(false);
    window_.setFramerateLimit(120);
    auto assetRoot = states_.levels().parent_path() / "assets";
    std::error_code assetError;
    if (!std::filesystem::is_directory(assetRoot, assetError)) assetRoot = std::filesystem::current_path() / "assets";
    resources_.load(assetRoot);
}
void Game::events() {
    while (const auto event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            return;
        }
        if (const auto* resize = event->getIf<sf::Event::Resized>()) surface_.resize(resize->size);
        Vec cursor{};
        if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>())
            cursor = surface_.logical(click->position);
        if (const auto input = input_.handle(*event, cursor)) {
            if (states_.handle(*input)) input_.clearTransient();
            if (states_.closed()) {
                window_.close();
                return;
            }
        }
    }
}
void Game::run() {
    sf::Clock clock;
    constexpr float fixedStep = 1.f / 120;
    float elapsed = 0;
    while (window_.isOpen()) {
        elapsed += std::min(clock.restart().asSeconds(), .10f);
        events();
        while (window_.isOpen() && elapsed >= fixedStep) {
            if (states_.update(fixedStep, input_.sample())) input_.clearTransient();
            for (const auto cue : states_.takeSounds()) resources_.play(cue);
            if (states_.closed()) window_.close();
            elapsed -= fixedStep;
        }
        if (!window_.isOpen()) break;
        window_.clear(sf::Color(18, 16, 31));
        states_.render(surface_);
        surface_.flush();
        window_.display();
    }
}
}
