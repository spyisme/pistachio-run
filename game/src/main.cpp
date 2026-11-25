#include "core/Game.hpp"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        const auto directory = argc > 0 ? std::filesystem::absolute(argv[0]).parent_path()
                                        : std::filesystem::current_path();
        pistachio::Game game(directory);
        game.run();
    } catch (const std::exception& error) {
        std::cerr << "Escape from Pistachio: " << error.what() << '\n';
        return 1;
    }
}
