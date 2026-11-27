#include "pistachio/Game.hpp"
#include <QApplication>
#include <QFileInfo>
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        const auto directory = QFileInfo(QCoreApplication::applicationDirPath()).filesystemFilePath();
        pistachio::Game game(directory);
        game.resize(game.sizeHint());
        game.show();
        return app.exec();
    } catch (const std::exception& error) {
        std::cerr << "Escape from Pistachio: " << error.what() << '\n';
        return 1;
    }
}
